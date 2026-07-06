#ifndef YOLODETECTOR_H
#define YOLODETECTOR_H

#include <QObject>
#include <QDebug>
#include <QFileInfo>
#include <QApplication>

#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/imgproc.hpp>

using namespace cv;
using namespace cv::dnn;

// YOLOv5 ONNX 车牌检测器 — 用深度学习定位车牌位置
class YOLODetector : public QObject
{
    Q_OBJECT

public:
    explicit YOLODetector(QObject *parent = nullptr);
    ~YOLODetector();

    // 加载 ONNX 模型
    bool loadModel(const QString &modelPath);

    // 检测图像中的车牌，返回 bounding box 列表
    // 每个 Rect 是一个车牌候选区域
    std::vector<Rect> detect(const Mat &frame, float confThreshold = 0.5f,
                             float nmsThreshold = 0.4f);

    bool isLoaded() const { return m_loaded; }

private:
    Net m_net;
    bool m_loaded = false;

    // YOLOv5 输入尺寸
    static const int INPUT_W = 640;
    static const int INPUT_H = 640;

    // 预处理：resize + normalize
    Mat preprocess(const Mat &frame);

    // 后处理：解析输出 + NMS
    std::vector<Rect> postprocess(const Mat &frame,
                                  const std::vector<Mat> &outputs,
                                  float confThreshold, float nmsThreshold);
};

#endif // YOLODETECTOR_H
