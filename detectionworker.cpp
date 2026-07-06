#include "detectionworker.h"
#include <QApplication>

DetectionWorker::DetectionWorker(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<Mat>("Mat");
    m_yolo = new YOLODetector(this);
}

void DetectionWorker::initModels()
{
    QString appDir = QApplication::applicationDirPath();
    m_pr.LoadSVM((appDir + "/model/svm_hist.xml").toStdString());
    m_pr.LoadANN((appDir + "/model/ann.xml").toStdString());
    m_pr.LoadChineseANN((appDir + "/model/ann_chinese.xml").toStdString());
    m_pr.LoadGrayChANN((appDir + "/model/annCh.xml").toStdString());
    m_pr.LoadChineseMapping((appDir + "/model/province_mapping").toStdString());

    QString yoloPath = appDir + "/plate_detect.onnx";
    m_useYOLO = m_yolo->loadModel(yoloPath);
    qDebug() << (m_useYOLO ? "🚀 识别线程：YOLO+EasyPR" : "⚠ 识别线程：EasyPR全流程");
}

void DetectionWorker::processFrame(Mat frame)
{
    if(frame.empty()) return;

    // 冷却期跳过
    if(m_cooldown.isValid() && m_cooldown.elapsed() < COOLDOWN_MS) return;

    QString plateStr;
    Mat plateImg;

    if(m_useYOLO) {
        // YOLO检测 + EasyPR识别
        std::vector<Rect> boxes = m_yolo->detect(frame, 0.6f, 0.4f);
        if(!boxes.empty()) {
            std::sort(boxes.begin(), boxes.end(),
                [](const Rect &a, const Rect &b) { return a.area() > b.area(); });

            // 发绿框位置给采集线程
            emit plateOverlay(QPoint(boxes[0].x, boxes[0].y),
                              boxes[0].width, boxes[0].height, "");

            // ★ 安全裁剪：确保ROI不超出图像边界
            int rx = std::max(0, boxes[0].x - boxes[0].width/2);
            int ry = std::max(0, boxes[0].y - boxes[0].height/2);
            int rw = std::min(boxes[0].width * 2, frame.cols - rx);
            int rh = std::min(boxes[0].height * 2, frame.rows - ry);
            Rect roi(rx, ry, rw, rh);
            Mat plateROI = frame(roi).clone();

            std::vector<CPlate> plates;
            m_pr.plateRecognize(plateROI, plates, 0);

            if(!plates.empty()) {
                std::sort(plates.begin(), plates.end(),
                    [](CPlate& a, CPlate& b) { return a.getPlateScore() > b.getPlateScore(); });
                QString raw = QString::fromLocal8Bit(plates[0].getPlateStr().c_str());
                QStringList parts = raw.split(":");
                plateStr = (parts.size() >= 2) ? parts[1].trimmed() : raw.trimmed();
                plateImg = plates[0].getPlateMat();
            }
            // ROI失败 → 全帧回退
            if(plateStr.length() < 7) {
                std::vector<CPlate> fb;
                m_pr.plateRecognize(frame, fb, 0);
                if(!fb.empty()) {
                    std::sort(fb.begin(), fb.end(),
                        [](CPlate& a, CPlate& b) { return a.getPlateScore() > b.getPlateScore(); });
                    QString raw = QString::fromLocal8Bit(fb[0].getPlateStr().c_str());
                    QStringList parts = raw.split(":");
                    plateStr = (parts.size() >= 2) ? parts[1].trimmed() : raw.trimmed();
                    plateImg = fb[0].getPlateMat();
                }
            }
        }
    } else {
        // EasyPR全流程
        std::vector<CPlate> plates;
        m_pr.plateRecognize(frame, plates, 0);
        if(!plates.empty()) {
            std::sort(plates.begin(), plates.end(),
                [](CPlate& a, CPlate& b) { return a.getPlateScore() > b.getPlateScore(); });
            QString raw = QString::fromLocal8Bit(plates[0].getPlateStr().c_str());
            QStringList parts = raw.split(":");
            plateStr = (parts.size() >= 2) ? parts[1].trimmed() : raw.trimmed();
            plateImg = plates[0].getPlateMat();
        }
    }

    if(!plateStr.isEmpty() && plateStr.length() >= 7 && plateStr != m_lastSubmitted) {
        m_lastSubmitted = plateStr;
        m_cooldown.start();
        qDebug() << "🚗 识别线程检测到:" << plateStr;
        emit plateDetected(plateStr, plateImg);
    } else if(plateStr.isEmpty()) {
        // 没检测到车牌，通知清除绿框
        emit clearOverlay();
    }
}
