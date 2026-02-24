#ifndef INFER_RESULT_H
#define INFER_RESULT_H

#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

// 统一的推理结果基类
struct InferResult {
    std::string model_type;  // 模型类型
    cv::Mat input_img;       // 输入图像
    double infer_time;       // 推理耗时
    
    virtual ~InferResult() = default;
};

// 人体姿态结构体
typedef struct {
    int person_id;
    std::vector<cv::Point2f> keypoints;  // 关键点坐标
    std::vector<float> scores;           // 关键点置信度
    float confidence;                    // 整体置信度
} HumanPose;

// 检测框结构体
typedef struct {
    int class_id;
    std::string class_name;
    float confidence;
    cv::Rect bbox;
} BBox;

// 姿态检测结果
struct PoseResult : public InferResult {
    std::vector<HumanPose> poses;  // 人体关键点
};

// 目标检测结果
struct DetResult : public InferResult {
    std::vector<BBox> bboxes;      // 检测框
};

#endif // INFER_RESULT_H
