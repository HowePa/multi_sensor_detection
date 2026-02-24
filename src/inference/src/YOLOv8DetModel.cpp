#include <rclcpp/rclcpp.hpp>
#include "inference/YOLOv8DetModel.h"
#include "inference/InferResult.h"

// YOLOv8DetModel 实现
YOLOv8DetModel::YOLOv8DetModel()
    : is_loaded_(false), conf_thresh_(0.5), input_size_(640, 640) {
}

YOLOv8DetModel::~YOLOv8DetModel() {
    unload();
}

bool YOLOv8DetModel::load(const std::string& model_path, const std::string& device) {
    model_path_ = model_path;
    device_ = device;
    
    // 模拟加载模型
    RCLCPP_INFO(rclcpp::get_logger("YOLOv8DetModel"), "Loading YOLOv8Det model from: %s on device: %s", model_path.c_str(), device.c_str());
    
    // 模拟加载成功
    is_loaded_ = true;
    return true;
}

std::shared_ptr<InferResult> YOLOv8DetModel::infer(const cv::Mat& input) {
    if (!is_loaded_) {
        RCLCPP_ERROR(rclcpp::get_logger("YOLOv8DetModel"), "Model not loaded");
        return nullptr;
    }
    
    // 记录推理开始时间
    auto start = cv::getTickCount();
    
    // 模拟目标检测推理
    auto result = std::make_shared<DetResult>();
    result->model_type = get_model_type();
    result->input_img = input;
    
    // 模拟检测结果
    BBox bbox1;
    bbox1.class_id = 0;
    bbox1.class_name = "person";
    bbox1.confidence = 0.92;
    bbox1.bbox = cv::Rect(500, 300, 150, 300);
    
    BBox bbox2;
    bbox2.class_id = 2;
    bbox2.class_name = "car";
    bbox2.confidence = 0.88;
    bbox2.bbox = cv::Rect(800, 400, 200, 100);
    
    result->bboxes.push_back(bbox1);
    result->bboxes.push_back(bbox2);
    
    // 计算推理耗时
    auto end = cv::getTickCount();
    result->infer_time = (end - start) / cv::getTickFrequency() * 1000;
    
    return result;
}

void YOLOv8DetModel::unload() {
    if (is_loaded_) {
        RCLCPP_INFO(rclcpp::get_logger("YOLOv8DetModel"), "Unloading YOLOv8Det model");
        is_loaded_ = false;
    }
}

std::string YOLOv8DetModel::get_model_type() const {
    return "yolov8_det";
}

void YOLOv8DetModel::set_conf_thresh(float thresh) {
    conf_thresh_ = thresh;
}

bool YOLOv8DetModel::is_loaded() const {
    return is_loaded_;
}
