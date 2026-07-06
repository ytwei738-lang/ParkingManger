#include "car.h"
#include <QChart>
#include <QPieSeries>
#include <QChartView>


#include "ui_car.h"
#include <login.h>
#include <QFileDialog>
#include <QFile>
#include <QDebug>
#include "pthreadpool.h"
#include <QResizeEvent>
#include <QPainter>
#include <QFont>
#include <QTextEdit>

Car::Car(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Car),
    timer(new QTimer(this))
{
    ui->setupUi(this);
    qDebug()<<"进入停车场主页";
    setWindowTitle("停车场管理系统车牌识别");
    mysql_C = new mysql;

    // ========== 加载全局样式表 ==========
    QFile qssFile(":/style.qss");
    if(qssFile.open(QFile::ReadOnly)) {
        setStyleSheet(qssFile.readAll());
        qssFile.close();
    } else {
        // 回退：文件不存在时用代码兜底
        qDebug() << "⚠ style.qss 未找到，使用默认样式";
    }

    // 摄像头预览框（动态创建，QSS无法覆盖）
    cameraLabel = new QLabel(ui->camera);
    cameraLabel->setGeometry(20, 10, 500, 282);
    cameraLabel->setMinimumSize(100, 50);
    cameraLabel->setStyleSheet("border: 2px solid #1abc9c; border-radius: 6px; background-color: #1a1a2e;");
    cameraLabel->raise();

    // 监控页面：隐藏过时的QtCamera遗留按钮
    ui->thread_camera_init->hide();
    ui->thread_release->hide();
    ui->comboBox->hide();
    ui->camera_open_button->hide();

    video_Init();
    videowidget->hide();   // 初始隐藏，播放视频时才显示

    // ★ 用 OpenCV 实时摄像头替换 QCamera
    cameraThread = new QThread(this);
    cameraScanner = new CameraScanner;
    cameraScanner->moveToThread(cameraThread);

    // 接收实时画面（CameraScanner 已在采集线程画好绿框）

    // ★ 监控页面创建识别日志
    QTextEdit *detectLog = new QTextEdit(ui->camera_page);
    detectLog->setGeometry(730, 50, 340, 511);
    detectLog->setReadOnly(true);
    detectLog->setStyleSheet("background-color: #1a1a2e; color: #00ff88; font: 12pt 'Consolas'; border: 1px solid #333;");
    detectLog->setPlaceholderText("识别日志...");

    // 接收实时画面 → 根据当前页面路由到大框或小框
    connect(cameraScanner, &CameraScanner::frameReady, this, [=](QImage frame) {
        if(frame.isNull()) return;
        QPixmap pix = QPixmap::fromImage(frame);
        if(ui->stack->currentIndex() == 3) {
            ui->camera_label->setPixmap(
                pix.scaled(611, 511, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            cameraLabel->setPixmap(
                pix.scaled(500, 282, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    });

    // 车牌检测 → 自动入库（由 DetectionWorker 独立线程处理，已移至下方）

    // 启动摄像头线程
    cameraThread->start();
    QTimer::singleShot(200, cameraScanner, [this]() {
        cameraScanner->startScan();
    });

    // ★ 识别线程（独立线程，不卡画面）
    QThread *detectThread = new QThread(this);
    detectWorker = new DetectionWorker;
    detectWorker->moveToThread(detectThread);
    detectThread->start();

    // 视频识别定时器：播放视频时每2秒抓一帧送识别
    videoDetectTimer = new QTimer(this);
    connect(videoDetectTimer, &QTimer::timeout, this, [this]() {
        if(!detectWorker || fileName.isEmpty()) return;
        // 用OpenCV抓当前帧
        VideoCapture cap(fileName.toStdString());
        if(!cap.isOpened()) return;
        cap.set(CAP_PROP_POS_MSEC, player->position());
        Mat frame;
        cap.read(frame);
        if(!frame.empty()) {
            QMetaObject::invokeMethod(detectWorker, "processFrame",
                Qt::QueuedConnection, Q_ARG(Mat, frame));
        }
    });

    // 采集线程 → 识别线程：每3秒发一帧快照
    connect(cameraScanner, &CameraScanner::frameForDetection,
            detectWorker, &DetectionWorker::processFrame);

    // 识别线程 → 采集线程：更新/清除绿框
    connect(detectWorker, &DetectionWorker::plateOverlay,
            cameraScanner, &CameraScanner::drawPlateBox);
    connect(detectWorker, &DetectionWorker::clearOverlay,
            cameraScanner, &CameraScanner::clearPlateBox);

    // 识别线程 → 主线程：车牌识别结果
    connect(detectWorker, &DetectionWorker::plateDetected, this,
            [=](QString plateStr, Mat plateImg) {
        if(plateStr == lastPlate && !plateStr.isEmpty()) return;
        lastPlate = plateStr;
        if(!plateImg.empty()) {
            QImage qImg(plateImg.data, plateImg.cols, plateImg.rows,
                        static_cast<int>(plateImg.step), QImage::Format_RGB888);
            ui->screen_label->setPixmap(QPixmap::fromImage(qImg));
        }
        ui->Car_idinput->setText(plateStr);
        ui->Car_output->setText(plateStr);
        QString timeStr = QDateTime::currentDateTime().toString("hh:mm:ss");
        detectLog->append(QString("[%1] 🚗 %2 → 自动入库").arg(timeStr, plateStr));
        qDebug() << "🚗 自动入库:" << plateStr;
        on_submitCar_clicked(true);  // silent=true，不弹窗
    });

    // 在识别线程中初始化模型（延迟执行）
    QTimer::singleShot(500, detectWorker, &DetectionWorker::initModels);

    // ★ 启动 TCP 通知服务器
    tcpServer = new TcpNotifyServer(this);
    if(tcpServer->start(9527)) {
        connect(tcpServer, &TcpNotifyServer::reservationUpdated, this, [=]() {
            qDebug() << "🔄 TCP通知：预约数据变更，更新饼图";
            park_num();
        });
    }
    qDebug() << "🟢 系统就绪";

    QThread* t1 = new QThread;
    QThread* t2 = new QThread;

    park_num();

    UpdataPie* upPie = new UpdataPie;
    upPie->moveToThread(t2);
    t2->start();
    connect(this,&Car::UpPieData,upPie,&UpdataPie::CheckPie);
    connect(upPie,&UpdataPie::PieChanged,this,&Car::create_pie);

    emit UpPieData(mysql_C->Parking_name,mysql_C->reserve,mysql_C->parking_now_count);

    connect(this,&Car::now_count_acc_signal,mysql_C,&mysql::parking_acc);
    connect(this,&Car::now_count_dec_signal,mysql_C,&mysql::parking_dec);

    ui->stack->setCurrentIndex(0);
    connect(ui->MainButton,&QPushButton::clicked,this,&Car::SwitchPage);
    connect(ui->messageButton,&QPushButton::clicked,this,&Car::SwitchPage);
    connect(ui->CtrolButton,&QPushButton::clicked,this,&Car::SwitchPage);
    connect(ui->check_camera,&QPushButton::clicked,this,&Car::SwitchPage);

    PlateRecognize *Rec  = new PlateRecognize;
    Rec->moveToThread(t1);
    t1->start();
    connect(this,&Car::Plate_start,Rec,&PlateRecognize::Recognize);
    connect(Rec,&PlateRecognize::Recogned,this,[=](Mat localImg,QString plateStr)
            {
                Mat plateImg = localImg.clone();
                QImage qPlateImg(plateImg.data,plateImg.cols,plateImg.rows,static_cast<int>(plateImg.step), QImage::Format_RGB888);
                ui->screen_label->setPixmap(QPixmap::fromImage(qPlateImg));
                ui->Car_idinput->setText(plateStr);
                ui->Car_output->setText(plateStr);

                // ★ 防止同一车牌重复入库（同一辆车扫到多次只入库一次）
                if(plateStr == lastPlate && !plateStr.isEmpty()) {
                    qDebug() << "⏭ 跳过重复车牌:" << plateStr;
                    return;
                }
                lastPlate = plateStr;

                // ★ 识别后自动提交入库
                on_submitCar_clicked();
            });

    QThreadPool::globalInstance()->setMaxThreadCount(4);
}

Car::~Car()
{
    // 停止摄像头扫描
    if(cameraScanner) {
        cameraScanner->stopScan();
    }
    cameraThread->quit();
    cameraThread->wait();
    mysql_C->mysql_close();
    delete ui;
}

void Car::SwitchPage(){
    QPushButton *button = qobject_cast<QPushButton*>(sender());
    if(button==ui->MainButton) {
        ui->stack->setCurrentIndex(0);
        videowidget->hide();
        cameraLabel->raise();
        cameraLabel->show();
        videoDetectTimer->stop();  // 停止视频识别
    }
    else if(button==ui->messageButton) {
        ui->stack->setCurrentIndex(1);
    }
    else if(button==ui->CtrolButton) {
        ui->stack->setCurrentIndex(2);
    }
    else if (button==ui->check_camera) {
        ui->stack->setCurrentIndex(3);
        // 停止视频播放
        if(player->playbackState() == QMediaPlayer::PlayingState
            || player->playbackState() == QMediaPlayer::PausedState)
        {
            player->stop();
        }
        // 隐藏首页小画面，监控页使用大画面 ui->camera_label
        videowidget->hide();
        // 确保扫描在运行
        if(!m_scanPaused && cameraScanner) {
            QMetaObject::invokeMethod(cameraScanner, "startScan", Qt::QueuedConnection);
        }
    }
}

bool Car::checkPlateNumber(QString license_plate)
{
    if(license_plate.length() != 7&&license_plate.length() != 8)
    {
        QMessageBox::information(this,"入场失败","车牌号位数不对");
        ui->Car_idinput->clear();
        return false;
    }
    QString province = "京津沪渝冀豫云辽黑湘皖鲁新苏浙赣鄂桂甘晋蒙陕吉闽贵粤青藏川宁琼";
    if(!province.contains(license_plate.left(1)))
    {
        ui->Car_idinput->clear();
        QMessageBox::information(this,"入场失败","首字母不含省份");
        return false;
    }
    QString letter = "ABCDEFGHJKLMNPQRSTUVWXYZ";
    if(!letter.contains(license_plate.mid(1,1)))
    {
        QMessageBox::information(this,"入场失败","第二位不符合规定");
        ui->Car_idinput->clear();
        return false;
    }
    return true;
}

void Car::on_CtrolButton_clicked()
{
    timer->stop();
    // 修复 state() → playbackState()
    bool videoRunning = (player->playbackState() == QMediaPlayer::PlayingState || player->playbackState() == QMediaPlayer::PausedState);
    if(videoRunning)
    {
        player->stop();
        videowidget->setVisible(false);
    }

    QStringList header;
    header<<"ID"<<"账户"<<"密码"<<"手机号"<<"姓名";
    ui->tablectrol->setHorizontalHeaderLabels(header);

    QString sqlstr="select id,username,password,telephone,truename  from USER;";
    q.prepare(sqlstr);
    int i = 0;
    if(q.exec())
    {
        while (q.next()) {
            ui->tablectrol->setRowCount(i+1);
            ui->tablectrol->setItem(i,0,new QTableWidgetItem(q.value(0).toString()));
            ui->tablectrol->item(i,0)->setTextAlignment(Qt::AlignVCenter|Qt::AlignHCenter);
            ui->tablectrol->item(i,0)->setFlags(ui->tablectrol->item(i,0)->flags()^Qt::ItemIsEditable);

            ui->tablectrol->setItem(i,1,new QTableWidgetItem(q.value(1).toString()));
            ui->tablectrol->item(i,1)->setTextAlignment(Qt::AlignVCenter|Qt::AlignHCenter);
            ui->tablectrol->setItem(i,2,new QTableWidgetItem(q.value(2).toString()));
            ui->tablectrol->item(i,2)->setTextAlignment(Qt::AlignVCenter|Qt::AlignHCenter);
            ui->tablectrol->setItem(i,3,new QTableWidgetItem(q.value(3).toString()));
            ui->tablectrol->item(i,3)->setTextAlignment(Qt::AlignVCenter|Qt::AlignHCenter);
            ui->tablectrol->setItem(i,4,new QTableWidgetItem(q.value(4).toString()));
            ui->tablectrol->item(i,4)->setTextAlignment(Qt::AlignVCenter|Qt::AlignHCenter);
            i++;
        }
        ui->tablectrol->setRowCount(i+1);
    }
}

void Car::on_ButtonModify_clicked()
{
    int row = ui->tablectrol->currentRow();
    qDebug()<<row;
    if(row>=0)
    {
        QString ID = ui->tablectrol->item(row,0)->text();
        QString username = ui->tablectrol->item(row,1)->text();
        QString password = ui->tablectrol->item(row,2)->text();
        QString telephone = ui->tablectrol->item(row,3)->text();
        if(telephone.length()>11)
        {
            QMessageBox::information(this,"添加失败","您输入的手机号不符合11位");
            return;
        }
        QString truename = ui->tablectrol->item(row,4)->text();
        // ★ 参数化查询
        q.prepare("UPDATE USER SET username=:user, password=:pass, telephone=:tel, truename=:name WHERE id=:id");
        q.bindValue(":user", username);
        q.bindValue(":pass", password);
        q.bindValue(":tel", telephone);
        q.bindValue(":name", truename);
        q.bindValue(":id", ID);
        if (q.exec()) {
            if (q.numRowsAffected() == 1) {
                qDebug() << "User updated successfully.";
                Car::on_CtrolButton_clicked();
            } else {
                qDebug() << "Could not update user with ID:" << ID;
            }
        } else {
            qDebug() << "Error executing SQL statement:" << q.lastError().text();
        }
    }
}

void Car::on_ButtonADD_clicked()
{
    int row = ui->tablectrol->currentRow();
    qDebug()<<row;
    if(row>=0)
    {
        QString ID = ui->tablectrol->item(row,0)->text();
        QString username = ui->tablectrol->item(row,1)->text();
        QString password = ui->tablectrol->item(row,2)->text();
        QString telephone = ui->tablectrol->item(row,3)->text();
        if(telephone.length()>11)
        {
            QMessageBox::information(this,"添加失败","您输入的手机号不符合11位");
            return ;
        }
        QString truename = ui->tablectrol->item(row,4)->text();
        // ★ 参数化查询
        QSqlQuery qAdd;
        qAdd.prepare("insert into USER(id,username,password,telephone,truename) values(:id,:user,:pass,:tel,:name)");
        qAdd.bindValue(":id", ID);
        qAdd.bindValue(":user", username);
        qAdd.bindValue(":pass", password);
        qAdd.bindValue(":tel", telephone);
        qAdd.bindValue(":name", truename);
        if (qAdd.exec())
        {
            qDebug() << "User Add successfully.";
            ui->tablectrol->item(row,0)->setFlags(ui->tablectrol->item(row,0)->flags()^Qt::ItemIsEditable);
            Car::on_CtrolButton_clicked();
        }
        else
        {
            qDebug() << "User Add error" << ID << qAdd.lastError().text();
        }
    }
}

void Car::on_ButtonDelete_clicked()
{
    int row = ui->tablectrol->currentRow();
    qDebug()<<row;
    if(row>=0)
    {
        QString ID = ui->tablectrol->item(row,0)->text();
        QSqlQuery qDel;
        qDel.prepare("DELETE FROM USER WHERE id = :id");
        qDel.bindValue(":id", ID);
        if (qDel.exec())
        {
            qDebug() << "User Delete successfully.";
            ui->tablectrol->item(row,0)->setFlags(ui->tablectrol->item(row,0)->flags() | Qt::ItemIsEditable);
            Car::on_CtrolButton_clicked();
        }
        else
        {
            qDebug() << "User Delete error" << ID << qDel.lastError().text();
        }
    }
}

void Car::on_submitCar_clicked(bool silent)
{
    QString license_plate = ui->Car_idinput->text();
    if(!checkPlateNumber(license_plate))
    {
        qDebug()<<license_plate ;
        return;
    }
    if((mysql_C->parking_now_count+mysql_C->reserve)>mysql_C->parking_count)
    {
        qDebug()<<"现有车位"<<mysql_C->parking_now_count<<"预约量:"<<mysql_C->reserve<<"总车位:"<<mysql_C->parking_count;
        if(!silent) QMessageBox::information(this,"入场失败","当前停车场已满！");
        return ;
    }

    q.prepare("SELECT id FROM car WHERE license_plate = :license_plate AND check_out_time IS NULL LIMIT 1;");
    q.bindValue(":license_plate", license_plate);
    q.exec();

    if(q.next())
    {
        if(!silent) QMessageBox::information(this,"入场失败","车辆仍未出场");
        ui->Car_idinput->clear();
        return ;
    }
    QDateTime currentDateTime = QDateTime::currentDateTime();
    QString formattedDateTime = currentDateTime.toString("yyyy-MM-dd hh:mm:ss");
    QString location = mysql_C->Parking_name;
    QSqlQuery qCar;
    qCar.prepare("INSERT INTO CAR (license_plate, check_in_time, location) VALUES (:plate, :time, :loc)");
    qCar.bindValue(":plate", license_plate);
    qCar.bindValue(":time", formattedDateTime);
    qCar.bindValue(":loc", location);
    if(qCar.exec())
    {
        qDebug()<<"车牌数据插入成功";
        ui->Car_idinput->clear();
        if(!silent) QMessageBox::information(this,"停车入库","车牌入库成功!");
        emit now_count_acc_signal();
        park_num();
    }
    else {
        qDebug()<<"车牌插入失败";
        if(!silent) QMessageBox::information(this,"停车入库","车牌入库失败！！");
    }
}

void Car::on_messageButton_clicked()
{
    timer->stop();
    // 修复 state() → playbackState()
    bool videoRunning = (player->playbackState() == QMediaPlayer::PlayingState || player->playbackState() == QMediaPlayer::PausedState);
    if(videoRunning)
    {
        player->stop();
        videowidget->setVisible(false);
    }
    ui->tableCar->verticalHeader()->setVisible(false);
    QStringList header;
    header<<"ID"<<"车牌号"<<"入库时间"<<"出库时间"<<"费用"<<"停车地点"<<"车费单价";
    ui->tableCar->setHorizontalHeaderLabels(header);
    ui->tableCar->setColumnWidth(2, 200);
    ui->tableCar->setColumnWidth(3, 200);
    ui->tableCar->setRowCount(0);
    QString sqlstrCar="SELECT id, license_plate, check_in_time, check_out_time, fee, location, P_fee FROM CAR JOIN parking ON Car.location = parking.P_name ORDER BY check_in_time DESC;";
    QSqlQuery q;
    q.prepare(sqlstrCar);
    int i = 0;
    if(q.exec())
    {
        while (q.next()) {
            print_widget(q,i);
            i++;
        }
    }
}

void Car::park_num()
{
    QString park_name = mysql_C->Parking_name;
    q.prepare("SELECT P_now_count,P_all_count,P_reserve_count FROM parking WHERE P_name = :park_name;");
    q.bindValue(":park_name", park_name);
    if(!q.exec() || !q.next()) {
        qDebug() << "⚠ park_num查询失败，停车场可能未初始化";
        return;
    }
    QString now_count = q.value(0).toString();
    QString all_count = q.value(1).toString();
    QString reserve_count = q.value(2).toString();
    mysql_C->reserve = reserve_count.toInt();
    mysql_C->parking_now_count = now_count.toInt();
    create_pie(reserve_count.toInt());
}

int Car::fee_charge(QDateTime oldDateTime, QDateTime currentDateTime,QString license_plate)
{
    qint64 seconds = oldDateTime.secsTo(currentDateTime);
    long long hours = std::abs(seconds) / 3600LL;
    qDebug()<<seconds << hours;
    if(hours<0.5)
    {
        return 0;
    }
    QSqlQuery qFee;
    qFee.prepare("SELECT parking.P_fee FROM parking JOIN car ON car.location = parking.P_name WHERE CAR.license_plate = :plate");
    qFee.bindValue(":plate", license_plate);
    if(!qFee.exec() || !qFee.next()) {
        qDebug() << "⚠ fee_charge查询失败";
        return 0;
    }
    int p_fee = qFee.value(0).toInt();
    int fee = int(hours) * p_fee;
    return fee;
}

void Car::print_widget(QSqlQuery q,int i)
{
    ui->tableCar->setRowCount(i+1);
    ui->tableCar->setItem(i,0,new QTableWidgetItem(q.value(0).toString()));
    ui->tableCar->item(i,0)->setTextAlignment(Qt::AlignVCenter|Qt::AlignHCenter);
    ui->tableCar->item(i,0)->setFlags(ui->tableCar->item(i,0)->flags()^Qt::ItemIsEditable);
    ui->tableCar->setItem(i,1,new QTableWidgetItem(q.value(1).toString()));
    ui->tableCar->item(i,1)->setTextAlignment(Qt::AlignVCenter|Qt::AlignHCenter);

    QDateTimeEdit *editDateTime = new QDateTimeEdit();
    editDateTime->setDisplayFormat("yyyy-MM-dd hh:mm:ss");
    editDateTime->setDateTime(q.value(2).toDateTime());
    ui->tableCar->setCellWidget (i, 2, editDateTime);

    if (q.value(3).isNull())
    {
        ui->tableCar->setItem(i,3,new QTableWidgetItem(q.value(3).toString()));
        ui->tableCar->item(i,3)->setTextAlignment(Qt::AlignVCenter|Qt::AlignHCenter);
    }
    else
    {
        QDateTimeEdit *editDateTime2 = new QDateTimeEdit();
        editDateTime2->setDisplayFormat("yyyy-MM-dd hh:mm:ss");
        editDateTime2->setDateTime(q.value(3).toDateTime());
        ui->tableCar->setCellWidget(i, 3, editDateTime2);
    }
    ui->tableCar->setItem(i,4,new QTableWidgetItem(q.value(4).toString()));
    ui->tableCar->item(i,4)->setTextAlignment(Qt::AlignVCenter|Qt::AlignHCenter);
    ui->tableCar->setItem(i,5,new QTableWidgetItem(q.value(5).toString()));
    ui->tableCar->item(i,5)->setTextAlignment(Qt::AlignVCenter|Qt::AlignHCenter);
    ui->tableCar->setItem(i,6,new QTableWidgetItem(q.value(6).toString()));
    ui->tableCar->item(i,6)->setTextAlignment(Qt::AlignVCenter|Qt::AlignHCenter);
}

void Car::on_PieSliceHighlight(bool show)
{
    QPieSlice* slice = static_cast<QPieSlice *>(sender());
    slice->setExploded(show);
}

void Car::on_DeleteCar_clicked()
{
    QString license_plate = ui->Car_output->text();
    if(!checkPlateNumber(license_plate))
    {
        return;
    }
    // ★ 参数化查询
    QSqlQuery checkQuery;
    checkQuery.prepare("select id from CAR where license_plate = :plate AND check_out_time IS NULL");
    checkQuery.bindValue(":plate", license_plate);
    checkQuery.exec();
    if(!checkQuery.next())
    {
        QMessageBox::information(this,"出库检测","当前车牌不在车库当中!!");
        return;
    }
    // ★ 参数化查询
    QSqlQuery q;
    q.prepare("select check_in_time from CAR where license_plate = :plate ORDER BY check_in_time DESC");
    q.bindValue(":plate", license_plate);
    q.exec();
    if(!q.next()) {
        QMessageBox::information(this,"出库检测","查询入库时间失败!");
        return;
    }
    QDateTime oldDateTime = q.value(0).toDateTime();
    QDateTime currentDateTime = QDateTime::currentDateTime();
    QString formattedDateTime = currentDateTime.toString("yyyy-MM-dd hh:mm:ss");
    int fee = fee_charge(oldDateTime,currentDateTime,license_plate);
    q.prepare("UPDATE CAR SET check_out_time=:check_out_time, fee=:fee WHERE license_plate=:license_plate");
    q.bindValue(":check_out_time", formattedDateTime);
    q.bindValue(":fee", fee);
    q.bindValue(":license_plate", license_plate);
    if(q.exec())
    {
        qDebug()<<"车辆出库成功";
        ui->Car_output->clear();
        QString message = QString("出库成功，车牌号'%1'需要支付'%2'元").arg(license_plate, QString::number(fee, 'f', 2));
        QMessageBox::information(this,"停车出库",message);
        emit now_count_dec_signal();
        park_num();
    }
    else {
        qDebug()<<"车牌出库失败";
        QMessageBox::information(this,"停车出库","车牌出库失败！！");
    }
}

void Car::on_Carcheck_clicked()
{
    QString Car_name = ui->find_lineEdit->text();
    QDateTime begin_datetimes = ui->begin_dateTimeEdit->dateTime();
    QDateTime end_datetimes = ui->end_dateTimeEdit->dateTime();
    QString begin_time = begin_datetimes.toString("yyyy-MM-dd hh:mm:ss");
    QString end_time = end_datetimes.toString("yyyy-MM-dd hh:mm:ss");
    if(Car_name.isEmpty())
    {
        q.prepare("SELECT id, license_plate, check_in_time, check_out_time, fee, location, P_fee from car JOIN parking ON car.location = parking.P_name WHERE check_in_time BETWEEN :begin_time AND :end_time;");
        q.bindValue(":begin_time", begin_time);
        q.bindValue(":end_time", end_time);
        int i = 0;
        if(q.exec())
        {
            while (q.next()) {
                print_widget(q,i);
                i++;
            }
        }
    }
    else
    {
        q.prepare("SELECT id, license_plate, check_in_time, check_out_time, fee, location, P_fee from car JOIN parking ON car.location = parking.P_name WHERE check_in_time BETWEEN :begin_time AND :end_time AND license_plate =:Car_name;");
        q.bindValue(":begin_time", begin_time);
        q.bindValue(":end_time", end_time);
        q.bindValue(":Car_name",Car_name);
        int i = 0;
        if(q.exec())
        {
            while (q.next())
            {
                print_widget(q,i);
                i++;
            }
        }
    }
}

void Car::on_Car_delete_clicked()
{
    // 获取所有选中单元格
    QList<QTableWidgetItem*> selectedItems = ui->tableCar->selectedItems();
    if (selectedItems.isEmpty())
    {
        QMessageBox::warning(this, "提示", "请先选中一条或多条记录！");
        return;
    }

    QSet<int> deleteIdSet;
    int inCarCount = 0; // 统计选中行里「未出库车辆」的总数量

    // 遍历选中行，去重ID + 统计在库车辆数
    for (QTableWidgetItem* item : selectedItems)
    {
        int row = item->row();
        int carId = ui->tableCar->item(row, 0)->text().toInt();
        deleteIdSet.insert(carId);

        // 判断该行车辆是否未出库（出库时间控件为空=还在车库）
        QWidget* outWidget = ui->tableCar->cellWidget(row, 3);
        if (outWidget == nullptr)
        {
            inCarCount++;
        }
    }

    int totalDel = deleteIdSet.size();
    // 区分单条/多条确认弹窗文字
    QString tip = totalDel == 1
                      ? "确定删除这条停车记录？删除后无法恢复！"
                      : QString("你共选中 %1 条记录，确定全部删除？删除后无法恢复！").arg(totalDel);

    int ret = QMessageBox::question(this, "删除确认", tip, QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;

    // ★ 参数化批量删除（动态生成占位符 :id0, :id1, ...）
    QSqlQuery qBatDel;
    QStringList placeholders;
    int idx = 0;
    for (int id : deleteIdSet) {
        placeholders << QString(":id%1").arg(idx);
        idx++;
    }
    qBatDel.prepare("DELETE FROM CAR WHERE id IN (" + placeholders.join(",") + ")");
    idx = 0;
    for (int id : deleteIdSet) {
        qBatDel.bindValue(QString(":id%1").arg(idx), id);
        idx++;
    }

    if (qBatDel.exec())
    {
        QString sucTip = totalDel == 1
                             ? "单条记录删除成功"
                             : QString("批量删除%1条记录成功").arg(totalDel);
        QMessageBox::information(this, "操作成功", sucTip);

        // 关键修复：有几辆未出库车辆，就发送几次车位减少信号
        for(int i = 0; i < inCarCount; i++)
        {
            emit now_count_dec_signal();
        }

        // 刷新车辆表格
        Car::on_messageButton_clicked();
    }
    else
    {
        QMessageBox::critical(this, "删除失败", "数据库执行删除出错，请检查连接！");
        qDebug() << "批量删除失败:" << qBatDel.lastError().text();
    }
}

void Car::video_Init()
{
    player = new QMediaPlayer(this);
    videowidget = new QVideoWidget(ui->camera);
    videowidget->setGeometry(20, 10, 500, 282);

    // ★ Qt6 必须设置音频输出，否则视频可能无法播放
    audioOutput = new QAudioOutput(this);
    player->setAudioOutput(audioOutput);

    // ★ 默认不绑定videowidget，播放视频时才绑定（避免和摄像头冲突）
    // player->setVideoOutput(videowidget);  // 移到 on_fileopen_clicked 里动态绑定

    // ★ 错误监听：播放失败时能看到具体原因
    connect(player, &QMediaPlayer::errorOccurred, this, [=](QMediaPlayer::Error error, const QString &msg) {
        qDebug() << "❌ 视频播放错误 [code:" << int(error) << "]:" << msg;
    });

    connect(player,&QMediaPlayer::durationChanged,this,&Car::Get_Duration);
    connect(player, &QMediaPlayer::positionChanged, this, &Car::On_Position_Changed);
    connect(ui->horizontalSlider,&QSlider::valueChanged,this,&Car::Slider_Changed);
}

// camera_Init() 已移除，改为用 CameraScanner（OpenCV直接读摄像头）

void Car::on_fileopen_clicked()
{
    // 播放视频时显示videowidget
    player->setVideoOutput(videowidget);
    videowidget->setVisible(true);
    videowidget->raise();
    fileName = QFileDialog::getOpenFileName(this,"选择播放的视频文件","..\\");
    qDebug()<<"filename:"<<fileName;
    if(!fileName.isEmpty()) {
        player->setSource(QUrl::fromLocalFile(fileName));
        player->play();
        // ★ 启动视频识别定时器（每2秒抓帧送检测）
        videoDetectTimer->start(2000);
        qDebug() << "🎬 视频识别已启动";
    }
}

void Car::on_video_start_clicked()
{
    player->play();
    if(!fileName.isEmpty()) videoDetectTimer->start(2000);
}

void Car::on_video_pause_clicked()
{
    player->pause();
    videoDetectTimer->stop();
}

void Car::Get_Duration()
{
    ui->horizontalSlider->setMaximum(int(player->duration()));
}

void Car::Slider_Changed()
{
    pos = ui->horizontalSlider->value();
    player->setPosition(pos);
}

void Car::On_Position_Changed(qint64 position)
{
    ui->horizontalSlider->setValue(int(position));
}

void Car::on_camera_take_clicked()
{
    // 从正在播放的视频中截取一帧做车牌识别
    qint64 currentTime = player->position();
    player->setPosition(currentTime);
    QString filePath = player->source().toLocalFile();
    if(filePath.isEmpty()) {
        qDebug()<<"没有打开视频文件";
        return;
    }
    VideoCapture cap(filePath.toStdString());
    if(!cap.isOpened())
    {
        qDebug()<<"Failed to open file:"<<filePath;
        return;
    }
    cap.set(CAP_PROP_POS_MSEC, currentTime);
    Mat frame;
    cap.read(frame);
    if(!frame.empty()) {
        emit Plate_start(frame);
    }
}

void Car::on_camera_button_clicked()
{
    // 停止视频播放
    if(player->playbackState() == QMediaPlayer::PlayingState
        || player->playbackState() == QMediaPlayer::StoppedState
        || player->playbackState() == QMediaPlayer::PausedState)
    {
        player->stop();
    }
    // 摄像头由 CameraScanner 管理，无需额外操作
}

void Car::on_MainButton_clicked()
{
    timer->start(2000);
    // 隐藏videowidget，显示摄像头实时画面
    videowidget->hide();
    cameraLabel->raise();
    cameraLabel->show();
    park_num();
}

void Car::updateImage(QImage image)
{
    ui->label->setPixmap(QPixmap::fromImage(image));
}

void Car::resizeEvent(QResizeEvent *ev)
{
}

void Car::closeEvent(QCloseEvent *event)
{
    int ret=QMessageBox::information(this,"退出","你想要退出吗?",QMessageBox::Yes|QMessageBox::No);
    if(ret==QMessageBox::Yes){
        event->accept();
        qApp->exit();
    }
    else
        event->ignore();
}

void Car::create_pie(int reserve)
{
    mysql_C->reserve = reserve;
    int now = mysql_C->parking_now_count;
    int surplus = mysql_C->parking_count-mysql_C->parking_now_count-mysql_C->reserve;
    QPieSeries* series = new QPieSeries();
    series->append("预约数", reserve);
    series->append("入库数", now)->setColor("#FFA500");
    series->append("剩余数", surplus);
    series->setHoleSize(0.3);

    QPieSlice* lastSlice = nullptr;
    for(int i = 0;i < series->count();i++)
    {
        QPieSlice* slice = series->slices().at(i);
        slice->setLabel(slice->label()+QString::asprintf(":%.0f",slice->value()));
        if(slice->value()<10)
        {
            slice->setLabelVisible(false);
        }
        else {
            slice->setLabelVisible(true);
        }
        // 新式信号槽，替代SIGNAL/SLOT宏
        connect(slice, &QPieSlice::hovered, this, &Car::on_PieSliceHighlight);
        lastSlice = slice;
    }
    if(lastSlice)
    {
        lastSlice->setExploded(true);
        lastSlice->setExplodeDistanceFactor(0.1);
    }

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(mysql_C->Parking_name);
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->setBackgroundBrush(QBrush(QColor(255, 255, 255)));
    QChartView *chartView = new QChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);
    chartView->resize(532,371);
    QPixmap pixmap = chartView->grab();
    ui->label_pie->setPixmap(pixmap);
}

void Car::on_check_camera_clicked()
{
}
void Car::on_check_camera_customContextMenuRequested(const QPoint &pos)
{

}


void Car::on_camera_label_linkActivated(const QString &link)
{

}


void Car::on_camera_open_button_clicked()
{

}

// ========== 监控页面按钮 ==========

// 初始化/启动扫描
void Car::on_thread_camera_init_clicked()
{
    if(!cameraScanner) return;
    qDebug() << "🟢 监控页：启动扫描";
    m_scanPaused = false;
    QMetaObject::invokeMethod(cameraScanner, "startScan", Qt::QueuedConnection);
    ui->thread_pause->setText("暂停");
}

// 释放/停止扫描
void Car::on_thread_release_clicked()
{
    if(!cameraScanner) return;
    qDebug() << "🔴 监控页：停止扫描";
    cameraScanner->stopScan();
    m_scanPaused = false;
    ui->thread_pause->setText("暂停");
}

// 暂停/恢复扫描
void Car::on_thread_pause_clicked()
{
    if(!cameraScanner) return;
    m_scanPaused = !m_scanPaused;
    if(m_scanPaused) {
        qDebug() << "⏸ 监控页：暂停扫描";
        cameraScanner->stopScan();
        ui->thread_pause->setText("恢复");
    } else {
        qDebug() << "▶ 监控页：恢复扫描";
        QMetaObject::invokeMethod(cameraScanner, "startScan", Qt::QueuedConnection);
        ui->thread_pause->setText("暂停");
    }
}

