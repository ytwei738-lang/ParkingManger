#include "camerascanner.h"

CameraScanner::CameraScanner(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<Mat>("Mat");
    m_capTimer = new QTimer(this);
    m_detectTimer = new QTimer(this);
}

CameraScanner::~CameraScanner()
{
    stopScan();
}

void CameraScanner::startScan()
{
    if(m_running) return;

    qDebug() << "📷 打开摄像头...";
    m_cap.open(0, cv::CAP_DSHOW);
    if(!m_cap.isOpened()) m_cap.open(0);
    if(!m_cap.isOpened()) {
        qDebug() << "❌ 无法打开摄像头";
        return;
    }

    m_cap.set(CAP_PROP_FRAME_WIDTH, 960);
    m_cap.set(CAP_PROP_FRAME_HEIGHT, 540);
    qDebug() << "📐 摄像头:" << m_cap.get(CAP_PROP_FRAME_WIDTH)
             << "x" << m_cap.get(CAP_PROP_FRAME_HEIGHT);

    // 预热3帧
    for(int i = 0; i < 3; i++) { Mat tmp; m_cap >> tmp; }

    m_running = true;

    // ★ QTimer驱动采集（不阻塞，画面流畅）
    connect(m_capTimer, &QTimer::timeout, this, &CameraScanner::captureFrame);
    m_capTimer->start(55);  // ~18fps

    // ★ 每3秒发一帧给识别线程（识别在独立线程，不卡画面）
    connect(m_detectTimer, &QTimer::timeout, this, [this]() {
        if(!m_running) return;
        Mat snapshot;
        m_cap >> snapshot;
        if(!snapshot.empty()) {
            emit frameForDetection(snapshot.clone());
        }
    });
    m_detectTimer->start(500);

    qDebug() << "🟢 摄像头采集已启动（QTimer驱动，识别独立线程）";
}

void CameraScanner::captureFrame()
{
    if(!m_running) return;

    Mat frame;
    m_cap >> frame;
    if(frame.empty()) return;

    // 画绿框叠加
    {
        QMutexLocker lock(&m_overlayMutex);
        if(m_overlayValid) {
            rectangle(frame,
                Rect(m_overlayPos.x(), m_overlayPos.y(), m_overlayW, m_overlayH),
                Scalar(0, 255, 0), 3);
        }
    }

    // 缩小发显示
    Mat display;
    resize(frame, display, Size(640, 360));
    cvtColor(display, display, COLOR_BGR2RGB);
    QImage img(display.data, display.cols, display.rows,
               static_cast<int>(display.step), QImage::Format_RGB888);
    emit frameReady(img.copy());
}

void CameraScanner::stopScan()
{
    m_running = false;
    m_capTimer->stop();
    m_detectTimer->stop();
    if(m_cap.isOpened()) m_cap.release();
    qDebug() << "🔴 摄像头已停止";
}

void CameraScanner::drawPlateBox(QPoint topLeft, int width, int height, QString text)
{
    Q_UNUSED(text);
    QMutexLocker lock(&m_overlayMutex);
    m_overlayPos = topLeft;
    m_overlayW = width;
    m_overlayH = height;
    m_overlayValid = true;
}

void CameraScanner::clearPlateBox()
{
    QMutexLocker lock(&m_overlayMutex);
    m_overlayValid = false;
}
