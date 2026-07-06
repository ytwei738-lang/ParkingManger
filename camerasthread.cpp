#include "camerasthread.h"

Camera::Camera(int number)
{
    // Qt6 获取摄像头设备列表，替代 QCameraInfo
    QList<QCameraDevice> devList = QMediaDevices::videoInputs();
    if(devList.size() > 0 && number < devList.size())
    {
        QCameraDevice selectDev = devList.at(number);
        camera = new QCamera(selectDev, this);
    }

    // Qt6 必须使用会话绑定相机与截图器
    captureSession = new QMediaCaptureSession(this);
    imageCapture = new QImageCapture(this);

    // 绑定关系
    captureSession->setCamera(camera);
    captureSession->setImageCapture(imageCapture);

    camera_statue = true;
    camera->start();
}

Camera::~Camera()
{
    camera_statue = false;
    if(camera)
    {
        camera->stop();
    }
}

int Camera::getCameraCount()
{
    // Qt6 获取摄像头数量
    return QMediaDevices::videoInputs().size();
}

void Camera::CameraShow()
{
    // Qt6 QImageCapture 信号
    connect(imageCapture, &QImageCapture::imageCaptured,
            this, [=](int id, const QImage &preview)
            {
                qDebug()<<"图片传出";
                emit Camera_Image_signal(id, preview);
            });

    qDebug()<<"进入图片循环";
    while(camera_statue)
    {
        if(camera && camera->isActive())
        {
            qDebug()<<"开始抓取图片";
            imageCapture->capture();
        }
        QThread::msleep(1000);
    }
}
