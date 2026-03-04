#ifndef RENDER__VISUALIZATION_RENDERER_NODE_HPP_
#define RENDER__VISUALIZATION_RENDERER_NODE_HPP_

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <message/msg/inference_result.hpp>
#include <message/msg/alert.hpp>
#include <sensor_msgs/msg/nav_sat_fix.hpp>
#include <diagnostic_msgs/msg/diagnostic_array.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <memory>
#include <string>
#include <chrono>
#include <vector>
#include <map>

#include "render/renderer_manager.hpp"
#include "render/render_context.hpp"
#include "render/render_types.hpp"

namespace render
{

struct RenderChannel {
    std::string camera_id;
    std::string image_topic;
    std::string inference_topic;
    std::string output_topic;
    bool enabled;
    
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub;
    rclcpp::Subscription<message::msg::InferenceResult>::SharedPtr inference_sub;
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr rendered_pub;
    
    sensor_msgs::msg::Image::SharedPtr latest_image;
    message::msg::InferenceResult::SharedPtr latest_inference;
    
    double fps;
    int frame_count;
    std::chrono::steady_clock::time_point last_fps_time;
    
    RenderChannel() : enabled(true), fps(0.0), frame_count(0) {}
};

class VisualizationRendererNode : public rclcpp::Node
{
public:
    explicit VisualizationRendererNode(const rclcpp::NodeOptions& options = rclcpp::NodeOptions());
    ~VisualizationRendererNode() = default;

private:
    void initialize_parameters();
    void load_channel_configs();
    void initialize_renderers();
    void setup_subscribers_and_publishers();
    void setup_timers();
    
    void image_callback(const std::string& camera_id, const sensor_msgs::msg::Image::SharedPtr msg);
    void inference_callback(const std::string& camera_id, const message::msg::InferenceResult::SharedPtr msg);
    void gps_callback(const sensor_msgs::msg::NavSatFix::SharedPtr msg);
    void alert_callback(const message::msg::Alert::SharedPtr msg);
    
    void process_rendering(const std::string& camera_id);
    void publish_diagnostics();
    void update_fps();
    
    void load_config_from_yaml(const std::string& config_path);
    
    std::map<std::string, RenderChannel> channels_;
    
    rclcpp::Subscription<sensor_msgs::msg::NavSatFix>::SharedPtr gps_sub_;
    rclcpp::Subscription<message::msg::Alert>::SharedPtr alert_sub_;
    
    rclcpp::Publisher<diagnostic_msgs::msg::DiagnosticArray>::SharedPtr diagnostic_pub_;
    
    rclcpp::TimerBase::SharedPtr diagnostic_timer_;
    rclcpp::TimerBase::SharedPtr fps_timer_;
    
    RendererManager::Ptr renderer_manager_;
    
    sensor_msgs::msg::NavSatFix::SharedPtr latest_gps_;
    message::msg::Alert::SharedPtr latest_alert_;
    
    RenderConfig render_config_;
    
    std::string gps_topic_;
    std::string alert_topic_;
    std::string config_file_;
    
    double current_fps_;
    int frame_count_;
    std::chrono::steady_clock::time_point last_fps_time_;
};

}

#endif
