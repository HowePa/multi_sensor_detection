#include <rclcpp/rclcpp.hpp>
#include <signal.h>
#include "inference/InferenceNode.h"

// 全局节点指针，用于信号处理
std::shared_ptr<InferenceNode> g_node = nullptr;

// 信号处理函数
void signal_handler(int signal) {
    RCLCPP_INFO(rclcpp::get_logger("inference_main"), "Received signal %d, shutting down...", signal);
    
    // 节点会在析构时自动卸载模型
    g_node.reset();
    
    // 关闭 ROS2
    rclcpp::shutdown();
    
    exit(0);
}

int main(int argc, char * argv[]) {
    // 初始化 ROS2
    rclcpp::init(argc, argv);
    
    // 创建信号处理器
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // 创建推理节点
    g_node = std::make_shared<InferenceNode>();
    
    if (!g_node) {
        RCLCPP_ERROR(rclcpp::get_logger("inference_main"), "Failed to create InferenceNode");
        rclcpp::shutdown();
        return 1;
    }
    
    RCLCPP_INFO(rclcpp::get_logger("inference_main"), "Inference node started successfully");
    
    // 自旋节点
    rclcpp::spin(g_node);
    
    // 关闭 ROS2
    rclcpp::shutdown();
    
    return 0;
}
