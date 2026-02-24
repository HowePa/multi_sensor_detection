#ifndef BASE_MODEL_H
#define BASE_MODEL_H

#include <string>
#include <memory>
#include <opencv2/opencv.hpp>
#include "InferResult.h"

// 推理模型抽象基类
class BaseModel {
public:
    virtual ~BaseModel() = default;

    // 核心接口（必选）
    // 加载模型（路径/设备：CPU/GPU/TensorRT）
    virtual bool load(const std::string& model_path, const std::string& device) = 0;
    
    // 推理核心逻辑（输入图像，输出统一格式结果）
    virtual std::shared_ptr<InferResult> infer(const cv::Mat& input) = 0;
    
    // 卸载模型（释放显存/内存，切换前必须调用）
    virtual void unload() = 0;
    
    // 返回模型类型（如"yolov26m_pose"），用于工厂匹配
    virtual std::string get_model_type() const = 0;

    // 辅助接口（可选）
    // 设置置信度阈值（统一参数接口）
    virtual void set_conf_thresh(float thresh) = 0;
    
    // 判断模型是否加载成功
    virtual bool is_loaded() const = 0;
};

#endif // BASE_MODEL_H
