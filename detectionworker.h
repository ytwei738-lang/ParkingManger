#ifndef DETECTIONWORKER_H
#define DETECTIONWORKER_H

#include <QObject>
#include <QImage>
#include <QDebug>
#include <QElapsedTimer>
#include <opencv2/opencv.hpp>
#include "include/easypr.h"
#include "yolodetector.h"

using namespace cv;
using namespace easypr;

// 识别工作线程：接收摄像头画面，跑YOLO+EasyPR，结果通过信号返回
// 与摄像头采集线程分离，确保画面不卡顿
class DetectionWorker : public QObject
{
    Q_OBJECT

public:
    explicit DetectionWorker(QObject *parent = nullptr);
    void initModels();  // 在主线程构造后调用

signals:
    void plateDetected(QString plateStr, Mat plateImg);
    void plateOverlay(QPoint topLeft, int w, int h, QString text);
    void clearOverlay();  // 无车牌时清除绿框

public slots:
    void processFrame(Mat frame);  // 接收一帧做识别

private:
    YOLODetector *m_yolo = nullptr;
    CPlateRecognize m_pr;
    bool m_useYOLO = false;
    QString m_lastSubmitted;
    QElapsedTimer m_cooldown;
    static const int COOLDOWN_MS = 5000;
};

#endif // DETECTIONWORKER_H
