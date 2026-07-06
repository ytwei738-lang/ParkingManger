#include "yolodetector.h"

YOLODetector::YOLODetector(QObject *parent) : QObject(parent) {}

YOLODetector::~YOLODetector() {}

bool YOLODetector::loadModel(const QString &modelPath)
{
    if(!QFileInfo::exists(modelPath)) {
        qDebug() << "❌ YOLO模型文件不存在:" << modelPath;
        return false;
    }

    try {
        m_net = readNetFromONNX(modelPath.toStdString());
        // 使用 CPU 推理（如需 GPU 加速可改为 DNN_TARGET_CUDA）
        m_net.setPreferableBackend(DNN_BACKEND_OPENCV);
        m_net.setPreferableTarget(DNN_TARGET_CPU);

        m_loaded = true;
        qDebug() << "✅ YOLO模型加载成功:" << modelPath;
        return true;
    } catch(const cv::Exception &e) {
        qDebug() << "❌ YOLO模型加载失败:" << e.what();
        return false;
    }
}

Mat YOLODetector::preprocess(const Mat &frame)
{
    // YOLOv5 标准预处理：resize到640×640 + 归一化到[0,1]
    Mat blob;
    // BGR → RGB, resize, 除以255
    blobFromImage(frame, blob, 1.0 / 255.0, Size(INPUT_W, INPUT_H),
                  Scalar(), true, false);
    return blob;
}

std::vector<Rect> YOLODetector::postprocess(const Mat &frame,
                                             const std::vector<Mat> &outputs,
                                             float confThreshold,
                                             float nmsThreshold)
{
    std::vector<Rect> boxes;
    std::vector<float> confidences;
    std::vector<int> classIds;

    float xFactor = static_cast<float>(frame.cols) / INPUT_W;
    float yFactor = static_cast<float>(frame.rows) / INPUT_H;

    // YOLOv5 输出格式: [batch, 25200, 6]
    // 每行: [cx, cy, w, h, obj_conf, class_conf]
    // 或 [batch, num_boxes, 5+num_classes] 取决于具体模型

    for(const auto &output : outputs) {
        const float* data = output.ptr<float>();
        int dims = output.dims;
        int rows = (dims >= 2) ? output.size[1] : 0;
        int cols = (dims >= 3) ? output.size[2] : 0;

        // 调试：输出张量形状
        static int shapeLogCount = 0;
        if(shapeLogCount++ < 3) {
            qDebug() << "📐 YOLO输出形状: dims=" << dims
                     << "size[1]=" << rows << "size[2]=" << cols;
        }

        bool isYoloV5Format = (cols == 6 || cols == 7);

        for(int r = 0; r < rows; r++) {
            float confidence;
            int classId;
            float cx, cy, w, h;

            if(isYoloV5Format) {
                // YOLOv5 6列格式: cx, cy, w, h, score, class_id
                cx = data[0];
                cy = data[1];
                w = data[2];
                h = data[3];
                confidence = data[4];
                classId = static_cast<int>(data[5]);
                data += cols;
            } else {
                // YOLOv5 85列格式: cx, cy, w, h, obj_conf, class0_conf, ...
                cx = data[0];
                cy = data[1];
                w = data[2];
                h = data[3];
                float objConf = data[4];
                // 找最大类别置信度
                float maxClassConf = 0;
                classId = 0;
                for(int c = 0; c < (cols - 5); c++) {
                    if(data[5 + c] > maxClassConf) {
                        maxClassConf = data[5 + c];
                        classId = c;
                    }
                }
                confidence = objConf * maxClassConf;
                data += cols;
            }

            if(confidence >= confThreshold) {
                // 转换回原图坐标
                int left = static_cast<int>((cx - w/2) * xFactor);
                int top = static_cast<int>((cy - h/2) * yFactor);
                int width = static_cast<int>(w * xFactor);
                int height = static_cast<int>(h * yFactor);

                // 裁剪到图像边界内
                left = std::max(0, left);
                top = std::max(0, top);
                width = std::min(width, frame.cols - left);
                height = std::min(height, frame.rows - top);

                if(width > 10 && height > 10) {  // 过滤太小的框
                    boxes.push_back(Rect(left, top, width, height));
                    confidences.push_back(confidence);
                    classIds.push_back(classId);
                }
            }
        }
    }

    // NMS 去重
    std::vector<int> indices;
    NMSBoxes(boxes, confidences, confThreshold, nmsThreshold, indices);

    std::vector<Rect> result;
    for(int idx : indices) {
        result.push_back(boxes[idx]);
    }

    return result;
}

std::vector<Rect> YOLODetector::detect(const Mat &frame, float confThreshold,
                                        float nmsThreshold)
{
    if(!m_loaded) return {};

    try {
        Mat blob = preprocess(frame);
        m_net.setInput(blob);

        std::vector<Mat> outputs;
        m_net.forward(outputs, m_net.getUnconnectedOutLayersNames());

        return postprocess(frame, outputs, confThreshold, nmsThreshold);
    } catch(const cv::Exception &e) {
        qDebug() << "⚠ YOLO推理异常:" << e.what();
        return {};
    }
}

#include "moc_yolodetector.cpp"

