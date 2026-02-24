#include <rclcpp/rclcpp.hpp>
#include "inference/Yolov26mPoseModel.h"
#include "inference/InferResult.h"

// Yolov26mPoseModel 实现
Yolov26mPoseModel::Yolov26mPoseModel()
    : is_loaded_(false), conf_thresh_(0.5), input_size_(640, 640) {
}

Yolov26mPoseModel::~Yolov26mPoseModel() {
    unload();
}

bool Yolov26mPoseModel::load(const std::string& model_path, const std::string& device) {
    model_path_ = model_path;
    device_ = device;
    
    // 模拟加载模型（实际实现需要根据设备类型加载不同的模型）
    RCLCPP_INFO(rclcpp::get_logger("Yolov26mPoseModel"), "Loading Yolov26mPose model from: %s on device: %s", model_path.c_str(), device.c_str());
    
    // 模拟加载成功
    is_loaded_ = true;
    return true;
}

std::shared_ptr<InferResult> Yolov26mPoseModel::infer(const cv::Mat& input) {
    if (!is_loaded_) {
        RCLCPP_ERROR(rclcpp::get_logger("Yolov26mPoseModel"), "Model not loaded");
        return nullptr;
    }
    
    // 记录推理开始时间
    auto start = cv::getTickCount();
    
    // 模拟姿态检测推理
    auto result = std::make_shared<PoseResult>();
    result->model_type = get_model_type();
    result->input_img = input;
    
    // 模拟检测结果
    HumanPose pose;
    pose.person_id = 0;
    pose.confidence = 0.95;
    
    // 模拟 17 个关键点
    for (int i = 0; i < 17; i++) {
        pose.keypoints.push_back(cv::Point2f(100 + i * 20, 100 + i * 10));
        pose.scores.push_back(0.9f);
    }
    
    result->poses.push_back(pose);
    
    // 计算推理耗时
    auto end = cv::getTickCount();
    result->infer_time = (end - start) / cv::getTickFrequency() * 1000;
    
    return result;
}

void Yolov26mPoseModel::unload() {
    if (is_loaded_) {
        RCLCPP_INFO(rclcpp::get_logger("Yolov26mPoseModel"), "Unloading Yolov26mPose model");
        is_loaded_ = false;
    }
}

std::string Yolov26mPoseModel::get_model_type() const {
    return "yolov26m_pose";
}

void Yolov26mPoseModel::set_conf_thresh(float thresh) {
    conf_thresh_ = thresh;
}

bool Yolov26mPoseModel::is_loaded() const {
    return is_loaded_;
}
