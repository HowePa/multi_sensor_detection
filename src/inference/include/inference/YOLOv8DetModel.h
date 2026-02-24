#ifndef YOLOV8_DET_MODEL_H
#define YOLOV8_DET_MODEL_H

#include "BaseModel.h"

// YOLOv8DetModel - 目标检测模型
class YOLOv8DetModel : public BaseModel {
private:
    bool is_loaded_;
    std::string model_path_;
    std::string device_;
    float conf_thresh_;
    // 模型特定参数
    cv::Size input_size_;

public:
    YOLOv8DetModel();
    ~YOLOv8DetModel() override;

    // 核心接口实现
    bool load(const std::string& model_path, const std::string& device) override;
    std::shared_ptr<InferResult> infer(const cv::Mat& input) override;
    void unload() override;
    std::string get_model_type() const override;

    // 辅助接口实现
    void set_conf_thresh(float thresh) override;
    bool is_loaded() const override;
};

#endif // YOLOV8_DET_MODEL_H
