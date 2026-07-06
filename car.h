#ifndef CAR_H
#define CAR_H

#include <QWidget>
#include "mysql.h"
#include <QtSql>
#include <QDateTime>
#include <QRegularExpression>
#include <QDateTimeEdit>
#include <QTimer>
#include <QMediaPlayer>
#include <QVideoWidget>
#include <QAudioOutput>

// 实时摄像头扫描（OpenCV + EasyPR + 绿框标注）
#include "camerascanner.h"
#include "detectionworker.h"
#include "tcpserver.h"

#include <QFileDialog>
#include <QtGui/QScreen>

// 图表头文件
#include <QChart>
#include <QPieSeries>
#include <QChartView>

// OpenCV
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <QImage>
#include "opencv2/opencv.hpp"
#include "opencv2/core.hpp"
#include "opencv2/imgproc/types_c.h"

// 线程、自定义头文件
#include <QThreadPool>
#include "pthread.h"
#include <QMainWindow>
#include <QMessageBox>
#include <QCloseEvent>
#include "platerecognize.h"
#include "updatapie.h"
#include <QGraphicsColorizeEffect>
#include "pthreadpool.h"

using namespace cv;

// UI前置声明
namespace Ui {
class Car;
}

// QtCharts 命名空间前置声明，解决 QtCharts:: 未识别
namespace QtCharts {
class QChart;
class QPieSeries;
class QChartView;
class QPieSlice;
}

class Car : public QWidget
{
    Q_OBJECT

public:
    explicit Car(QWidget *parent = nullptr);
    ~Car();
    void SwitchPage();
    bool checkPlateNumber(QString);
    int fee_charge(QDateTime,QDateTime,QString);
    void print_widget(QSqlQuery q,int i);

signals:
    void starting(QSqlQuery q,QString name);
    void Camerathread_open_Signale();
    void Plate_start(Mat rgbImg);
    void Plate_Recognize(Mat rgbImg,QString plateStr);
    void UpPieData(QString m_Parking_name,int m_reserve,int m_now_count_L);
    void now_count_dec_signal();
    void now_count_acc_signal();
    void sendPlate_signal(mysql* mysql,QString license_plate,QString formattedDateTime,QString location);

private slots:
    void on_PieSliceHighlight(bool show);
    void park_num();
    void on_CtrolButton_clicked();
    void on_ButtonModify_clicked();
    void on_ButtonADD_clicked();
    void on_ButtonDelete_clicked();
    void on_submitCar_clicked(bool silent = false);
    void on_messageButton_clicked();
    void on_DeleteCar_clicked();
    void on_Carcheck_clicked();
    void on_Car_delete_clicked();
    void video_Init();
    void on_fileopen_clicked();
    void on_video_start_clicked();
    void on_video_pause_clicked();
    void Get_Duration();
    void Slider_Changed();
    void On_Position_Changed(qint64 position);
    void on_camera_take_clicked();
    void on_camera_button_clicked();
    void on_MainButton_clicked();
    void updateImage(QImage);

    // 监控页面按钮
    void on_thread_camera_init_clicked();  // 初始化/启动扫描
    void on_thread_release_clicked();      // 释放/停止扫描
    void on_thread_pause_clicked();        // 暂停/恢复扫描
    void on_check_camera_clicked();

    void on_check_camera_customContextMenuRequested(const QPoint &pos);

    void on_camera_label_linkActivated(const QString &link);

    void on_camera_open_button_clicked();

protected:
    void resizeEvent(QResizeEvent* ev) Q_DECL_OVERRIDE;
    void closeEvent(QCloseEvent *event)  Q_DECL_OVERRIDE;

private:
    Ui::Car *ui;
    mysql *mysql_C;
    QSqlQuery q;
    QMediaPlayer *player;
    QVideoWidget *videowidget;
    QAudioOutput *audioOutput;
    QLabel *cameraLabel;      // 显示OpenCV实时摄像头画面
    QString fileName;
    int pos;
    QPixmap pixmap;

    // 实时摄像头扫描（OpenCV读摄像头 + EasyPR检测 + 绿框）
    CameraScanner *cameraScanner;
    QThread *cameraThread;

    // TCP通知服务器
    TcpNotifyServer *tcpServer;
    // 识别线程引用（视频播放时需要）
    DetectionWorker *detectWorker;
    QTimer *videoDetectTimer;   // 视频播放时定时抓帧送识别

    QString lastPlate;           // 上一次识别的车牌，防止重复入库
    bool m_scanPaused = false;   // 监控页暂停扫描
    QWidget *centerWidget;

    // 图表变量，带QtCharts命名空间
    QtCharts::QChart *qchart;
    QtCharts::QPieSeries *series;
    QtCharts::QChartView *chartView;
    QtCharts::QPieSlice *slice;

    void PIE();
    easypr::CPlateRecognize m_plateRecognize;
    void create_pie(int reserve);

    // 修复QTimer报错：类内只声明，不在这new
    QTimer* timer;
};

#endif // CAR_H