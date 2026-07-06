#include "lbp.hpp"
#include "helper.hpp"
#include <cmath>
#include <limits>
#include <opencv2/opencv.hpp>

using namespace cv;

namespace libfacerec {

//------------------------------------------------------------------------------
// olbp_ 内部模板
//------------------------------------------------------------------------------
template <typename _Tp> static
    void olbp_(InputArray _src, OutputArray _dst) {
    Mat src = _src.getMat();
    _dst.create(src.rows - 2, src.cols - 2, CV_8UC1);
    Mat dst = _dst.getMat();
    dst.setTo(0);
    for (int i = 1; i < src.rows - 1; i++) {
        for (int j = 1; j < src.cols - 1; j++) {
            _Tp center = src.at<_Tp>(i, j);
            unsigned char code = 0;
            code |= (src.at<_Tp>(i - 1, j - 1) >= center) << 7;
            code |= (src.at<_Tp>(i - 1, j) >= center) << 6;
            code |= (src.at<_Tp>(i - 1, j + 1) >= center) << 5;
            code |= (src.at<_Tp>(i, j + 1) >= center) << 4;
            code |= (src.at<_Tp>(i + 1, j + 1) >= center) << 3;
            code |= (src.at<_Tp>(i + 1, j) >= center) << 2;
            code |= (src.at<_Tp>(i + 1, j - 1) >= center) << 1;
            code |= (src.at<_Tp>(i, j - 1) >= center) << 0;
            dst.at<unsigned char>(i - 1, j - 1) = code;
        }
    }
}

//------------------------------------------------------------------------------
// varlbp_ 内部模板
//------------------------------------------------------------------------------
template <typename _Tp> static
    inline void varlbp_(InputArray _src, OutputArray _dst, int radius, int neighbors) {
    Mat src = _src.getMat();
    _dst.create(src.rows - 2 * radius, src.cols - 2 * radius, CV_32FC1);
    Mat dst = _dst.getMat();
    dst.setTo(0.0);
    Mat _mean = Mat::zeros(src.rows, src.cols, CV_32FC1);
    Mat _delta = Mat::zeros(src.rows, src.cols, CV_32FC1);
    Mat _m2 = Mat::zeros(src.rows, src.cols, CV_32FC1);
    for (int n = 0; n < neighbors; n++) {
        // 修复：删除cv::，直接CV_PI
        float x = static_cast<float>(radius) * cos(2.0f * (float)CV_PI * n / static_cast<float>(neighbors));
        float y = static_cast<float>(radius) * -sin(2.0f * (float)CV_PI * n / static_cast<float>(neighbors));
        int fx = static_cast<int>(floor(x));
        int fy = static_cast<int>(floor(y));
        int cx = static_cast<int>(ceil(x));
        int cy = static_cast<int>(ceil(y));
        float ty = y - fy;
        float tx = x - fx;
        float w1 = (1 - tx) * (1 - ty);
        float w2 = tx  * (1 - ty);
        float w3 = (1 - tx) *      ty;
        float w4 = tx  *      ty;
        for (int i = radius; i < src.rows - radius; i++) {
            for (int j = radius; j < src.cols - radius; j++) {
                float t = static_cast<float>(w1*src.at<_Tp>(i + fy, j + fx) + w2*src.at<_Tp>(i + fy, j + cx) + w3*src.at<_Tp>(i + cy, j + fx) + w4*src.at<_Tp>(i + cy, j + cx));
                _delta.at<float>(i, j) = t - _mean.at<float>(i, j);
                _mean.at<float>(i, j) = (_mean.at<float>(i, j) + (_delta.at<float>(i, j) / (1.0f * (n + 1))));
                _m2.at<float>(i, j) = _m2.at<float>(i, j) + _delta.at<float>(i, j) * (t - _mean.at<float>(i, j));
            }
        }
    }
    for (int i = radius; i < src.rows - radius; i++) {
        for (int j = radius; j < src.cols - radius; j++) {
            dst.at<float>(i - radius, j - radius) = _m2.at<float>(i, j) / (1.0f * (neighbors - 1));
        }
    }
}

//------------------------------------------------------------------------------
// elbp_ 内部模板
//------------------------------------------------------------------------------
template <typename _Tp> static
    inline void elbp_(InputArray _src, OutputArray _dst, int radius, int neighbors) {
    Mat src = _src.getMat();
    _dst.create(src.rows - 2 * radius, src.cols - 2 * radius, CV_32SC1);
    Mat dst = _dst.getMat();
    dst.setTo(0);
    for (int n = 0; n < neighbors; n++) {
        // 修复：删除cv::前缀
        float x = static_cast<float>(-radius) * sin(2.0f*(float)CV_PI * n / static_cast<float>(neighbors));
        float y = static_cast<float>(radius) * cos(2.0f*(float)CV_PI * n / static_cast<float>(neighbors));
        int fx = static_cast<int>(floor(x));
        int fy = static_cast<int>(floor(y));
        int cx = static_cast<int>(ceil(x));
        int cy = static_cast<int>(ceil(y));
        float ty = y - fy;
        float tx = x - fx;
        float w1 = (1 - tx) * (1 - ty);
        float w2 = tx  * (1 - ty);
        float w3 = (1 - tx) *      ty;
        float w4 = tx  *      ty;
        for (int i = radius; i < src.rows - radius; i++) {
            for (int j = radius; j < src.cols - radius; j++) {
                float t = static_cast<float>(w1*src.at<_Tp>(i + fy, j + fx) + w2*src.at<_Tp>(i + fy, j + cx) + w3*src.at<_Tp>(i + cy, j + fx) + w4*src.at<_Tp>(i + cy, j + cx));
                dst.at<int>(i - radius, j - radius) += ((t > src.at<_Tp>(i, j)) || (std::fabs(t - src.at<_Tp>(i, j)) < std::numeric_limits<float>::epsilon())) << n;
            }
        }
    }
}

//------------------------------------------------------------------------------
// elbp0 内部模板（修复unsigned int报错）
//------------------------------------------------------------------------------
template <typename _Tp> static
    inline void elbp0(const Mat& src, Mat& dst, int radius, int neighbors) {
    neighbors = std::max(std::min(neighbors, 31), 1);
    dst = Mat::zeros(src.rows - 2 * radius, src.cols - 2 * radius, CV_32SC1);
    for (int n = 0; n < neighbors; n++) {
        // 修复：删除cv::前缀
        float x = static_cast<float>(radius) * cos(2.0f * (float)CV_PI * n / static_cast<float>(neighbors));
        float y = static_cast<float>(radius) * -sin(2.0f * (float)CV_PI * n / static_cast<float>(neighbors));
        int fx = static_cast<int>(floor(x));
        int fy = static_cast<int>(floor(y));
        int cx = static_cast<int>(ceil(x));
        int cy = static_cast<int>(ceil(y));
        float ty = y - fy;
        float tx = x - fx;
        float w1 = (1 - tx) * (1 - ty);
        float w2 = tx  * (1 - ty);
        float w3 = (1 - tx) *      ty;
        float w4 = tx  *      ty;
        for (int i = radius; i < src.rows - radius; i++) {
            for (int j = radius; j < src.cols - radius; j++) {
                float t = static_cast<float>(
                    w1*src.at<_Tp>(i + fy, j + fx) +
                    w2*src.at<_Tp>(i + fy, j + cx) +
                    w3*src.at<_Tp>(i + cy, j + fx) +
                    w4*src.at<_Tp>(i + cy, j + cx)
                    );
                // 使用int访问，消除DataType报错
                int val = dst.at<int>(i - radius, j - radius);
                val += ((t > src.at<_Tp>(i, j)) && (std::fabs(t - src.at<_Tp>(i, j)) > std::numeric_limits<float>::epsilon())) << n;
                dst.at<int>(i - radius, j - radius) = val;
            }
        }
    }
}

//------------------------------------------------------------------------------
// 对外API实现
//------------------------------------------------------------------------------
void olbp(InputArray src, OutputArray dst) {
    switch (src.getMat().type()) {
    case CV_8SC1:   olbp_<char>(src, dst); break;
    case CV_8UC1:   olbp_<unsigned char>(src, dst); break;
    case CV_16SC1:  olbp_<short>(src, dst); break;
    case CV_16UC1:  olbp_<unsigned short>(src, dst); break;
    case CV_32SC1:  olbp_<int>(src, dst); break;
    case CV_32FC1:  olbp_<float>(src, dst); break;
    case CV_64FC1:  olbp_<double>(src, dst); break;
    default: break;
    }
}

void varlbp(InputArray src, OutputArray dst, int radius, int neighbors) {
    switch (src.getMat().type()) {
    case CV_8SC1:   varlbp_<char>(src, dst, radius, neighbors); break;
    case CV_8UC1:   varlbp_<unsigned char>(src, dst, radius, neighbors); break;
    case CV_16SC1:  varlbp_<short>(src, dst, radius, neighbors); break;
    case CV_16UC1:  varlbp_<unsigned short>(src, dst, radius, neighbors); break;
    case CV_32SC1:  varlbp_<int>(src, dst, radius, neighbors); break;
    case CV_32FC1:  varlbp_<float>(src, dst, radius, neighbors); break;
    case CV_64FC1:  varlbp_<double>(src, dst, radius, neighbors); break;
    default: break;
    }
}

void elbp(InputArray src, OutputArray dst, int radius, int neighbors) {
    switch (src.getMat().type()) {
    case CV_8SC1:   elbp_<char>(src, dst, radius, neighbors); break;
    case CV_8UC1:   elbp_<unsigned char>(src, dst, radius, neighbors); break;
    case CV_16SC1:  elbp_<short>(src, dst, radius, neighbors); break;
    case CV_16UC1:  elbp_<unsigned short>(src, dst, radius, neighbors); break;
    case CV_32SC1:  elbp_<int>(src, dst, radius, neighbors); break;
    case CV_32FC1:  elbp_<float>(src, dst, radius, neighbors); break;
    case CV_64FC1:  elbp_<double>(src, dst, radius, neighbors); break;
    default: break;
    }
}

void elbp0(const Mat& src, Mat& dst, int radius, int neighbors) {
    switch (src.type()) {
    case CV_8SC1:   elbp0<char>(src, dst, radius, neighbors); break;
    case CV_8UC1:   elbp0<unsigned char>(src, dst, radius, neighbors); break;
    case CV_16SC1:  elbp0<short>(src, dst, radius, neighbors); break;
    case CV_16UC1:  elbp0<unsigned short>(src, dst, radius, neighbors); break;
    case CV_32SC1:  elbp0<int>(src, dst, radius, neighbors); break;
    case CV_32FC1:  elbp0<float>(src, dst, radius, neighbors); break;
    case CV_64FC1:  elbp0<double>(src, dst, radius, neighbors); break;
    default: break;
    }
}

// 修复：移除Q_UNUSED，标准C++屏蔽未使用参数警告
Mat spatial_histogram(InputArray _src, int numPatterns, int grid_x, int grid_y, bool /*normed*/) {
    Mat src = _src.getMat();
    int width = src.cols / grid_x;
    int height = src.rows / grid_y;
    Mat result = Mat::zeros(grid_x * grid_y, numPatterns, CV_32FC1);
    if (src.empty())
        return result.reshape(1, 1);
    int resultRowIdx = 0;
    for (int i = 0; i < grid_y; i++) {
        for (int j = 0; j < grid_x; j++) {
            Mat src_cell = Mat(src, Range(i*height, (i + 1)*height), Range(j*width, (j + 1)*width));
            Mat cell_hist = histc(src_cell, 0, (numPatterns - 1), true);
            Mat result_row = result.row(resultRowIdx);
            cell_hist.reshape(1, 1).convertTo(result_row, CV_32FC1);
            resultRowIdx++;
        }
    }
    return result.reshape(1, 1);
}

//------------------------------------------------------------------------------
// 对外包装函数
//------------------------------------------------------------------------------
Mat olbp(InputArray src) {
    Mat dst;
    olbp(src, dst);
    return dst;
}

Mat elbp(InputArray src, int radius, int neighbors) {
    Mat dst;
    elbp(src, dst, radius, neighbors);
    return dst;
}

Mat varlbp(InputArray src, int radius, int neighbors) {
    Mat dst;
    varlbp(src, dst, radius, neighbors);
    return dst;
}

} // libfacerec 命名空间结束