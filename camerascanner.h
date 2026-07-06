#ifndef CAMERASCANNER_H
#define CAMERASCANNER_H

#include <QObject>
#include <QImage>
#include <QDebug>
#include <QThread>
#include <QTimer>
#include <QElapsedTimer>
#include <QMutex>
#include <opencv2/opencv.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>

using namespace cv;

// 摄像头采集类 — 只负责抓画面，识别交给 DetectionWorker 独立线程
class CameraScanner : public QObject
{
    Q_OBJECT

public:
    explicit CameraScanner(QObject *parent = nullptr);
    ~CameraScanner();

signals:
    void frameReady(QImage frame);                    // 实时画面（带绿框）
    void frameForDetection(Mat frame);                // 发给识别线程的快照

public slots:
    void startScan();
    void stopScan();
    void drawPlateBox(QPoint topLeft, int width, int height, QString text);
    void clearPlateBox();

private slots:
    void captureFrame();

private:
    cv::VideoCapture m_cap;
    QTimer *m_capTimer;
    QTimer *m_detectTimer;
    bool m_running = false;

    // 绿框叠加信息（由主线程更新）
    QMutex m_overlayMutex;
    bool m_overlayValid = false;
    QPoint m_overlayPos;
    int m_overlayW = 0, m_overlayH = 0;
    QString m_overlayText;
};

#endif // CAMERASCANNER_H

