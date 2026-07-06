#ifndef CAMERASTHREAD_H
#define CAMERASTHREAD_H
#include <QMediaPlayer>
#include <QVideoWidget>

// Qt6 全新多媒体头文件，移除QCameraViewfinder/QCameraImageCapture
#include <QCamera>
#include <QCameraDevice>
#include <QMediaDevices>
#include <QImageCapture>
#include <QMediaCaptureSession>

#include <QFileDialog>
#include <QDateTime>
#include <QtGui/QScreen>
#include <QObject>
#include <QDebug>
#include <QImage>
#include <QString>
#include <QThread>
#include <iostream>

using namespace std;

//相机类：提供相机的基本操作
class Camera : public QObject
{
    Q_OBJECT

public:
    Camera(int number);  //传入初始化的摄像头编号
    ~Camera();

    static int getCameraCount();
signals:
    void Camera_Image_signal(int id,const QImage &preview);
public slots:
    void CameraShow();

private:
    QCamera *camera;
    // Qt6 核心会话类，替代旧的取景器绑定逻辑
    QMediaCaptureSession *captureSession;
    // 替换废弃 QCameraImageCapture
    QImageCapture *imageCapture;
    bool camera_statue = false;
};
#endif // CAMERASTHREAD_H
