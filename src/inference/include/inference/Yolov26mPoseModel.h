#ifndef YOLOV26M_POSE_MODEL_H
#define YOLOV26M_POSE_MODEL_H

#include "BaseModel.h"

// Yolov26mPoseModel - 姿态检测模型
class Yolov26mPoseModel : public BaseModel {
private:
    bool is_loaded_;
    std::string model_path_;
    std::string device_;
    float conf_thresh_;
    // 模型特定参数
    cv::Size input_size_;

public:
    Yolov26mPoseModel();
    ~Yolov26mPoseModel() override;

    // 核心接口实现
    bool load(const std::string& model_path, const std::string& device) override;
    std::shared_ptr<InferResult> infer(const cv::Mat& input) override;
    void unload() override;
    std::string get_model_type() const override;

    // 辅助接口实现
    void set_conf_thresh(float thresh) override;
    bool is_loaded() const override;
};

#endif // YOLOV26M_POSE_MODEL_H
