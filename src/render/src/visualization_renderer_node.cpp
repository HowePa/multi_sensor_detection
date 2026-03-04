#include "render/visualization_renderer_node.hpp"
#include "render/detection_renderer.hpp"
#include "render/pose_renderer.hpp"
#include "render/overlay_renderer.hpp"
#include "render/roi_renderer.hpp"
#include <cv_bridge/cv_bridge.h>
#include <yaml-cpp/yaml.h>
#include <fstream>
#include <functional>

namespace render
{

using namespace std::chrono_literals;

VisualizationRendererNode::VisualizationRendererNode(const rclcpp::NodeOptions& options)
: rclcpp::Node("visualization_renderer_node", options)
, current_fps_(0.0)
, frame_count_(0)
{
    initialize_parameters();
    load_channel_configs();
    initialize_renderers();
    setup_subscribers_and_publishers();
    setup_timers();
    
    last_fps_time_ = std::chrono::steady_clock::now();
    for (auto& pair : channels_) {
        pair.second.last_fps_time = std::chrono::steady_clock::now();
    }
    
    RCLCPP_INFO(get_logger(), "Visualization renderer node initialized with %zu channels", channels_.size());
}

void VisualizationRendererNode::initialize_parameters()
{
    declare_parameter("config_file", "");
    declare_parameter("gps_topic", "/sensors/gps_virtual/fix");
    declare_parameter("alert_topic", "/system/alerts");
    
    declare_parameter("detection.enabled", true);
    declare_parameter("pose.enabled", true);
    declare_parameter("overlay.enabled", true);
    declare_parameter("roi.enabled", true);
    
    declare_parameter("bounding_box.enabled", true);
    declare_parameter("bounding_box.line_width", 2);
    declare_parameter("label.enabled", true);
    declare_parameter("label.font_scale", 0.6);
    declare_parameter("label.show_confidence", true);
    declare_parameter("skeleton.enabled", true);
    declare_parameter("skeleton.line_width", 2);
    declare_parameter("timestamp.enabled", true);
    declare_parameter("fps.enabled", true);
    declare_parameter("gps.enabled", true);
    declare_parameter("alert_overlay.enabled", true);
    declare_parameter("statistics.enabled", true);
    
    gps_topic_ = get_parameter("gps_topic").as_string();
    alert_topic_ = get_parameter("alert_topic").as_string();
    config_file_ = get_parameter("config_file").as_string();
    
    render_config_.bounding_box.enabled = get_parameter("bounding_box.enabled").as_bool();
    render_config_.bounding_box.line_width = get_parameter("bounding_box.line_width").as_int();
    render_config_.label.enabled = get_parameter("label.enabled").as_bool();
    render_config_.label.font_scale = get_parameter("label.font_scale").as_double();
    render_config_.label.show_confidence = get_parameter("label.show_confidence").as_bool();
    render_config_.skeleton.enabled = get_parameter("skeleton.enabled").as_bool();
    render_config_.skeleton.line_width = get_parameter("skeleton.line_width").as_int();
    render_config_.timestamp.enabled = get_parameter("timestamp.enabled").as_bool();
    render_config_.fps.enabled = get_parameter("fps.enabled").as_bool();
    render_config_.gps.enabled = get_parameter("gps.enabled").as_bool();
    render_config_.alert_overlay.enabled = get_parameter("alert_overlay.enabled").as_bool();
    render_config_.statistics.enabled = get_parameter("statistics.enabled").as_bool();
    
    if (!config_file_.empty()) {
        load_config_from_yaml(config_file_);
    }
}

void VisualizationRendererNode::load_channel_configs()
{
    declare_parameter("channels", std::vector<std::string>());
    
    auto channel_ids = get_parameter("channels").as_string_array();
    
    if (channel_ids.empty()) {
        RCLCPP_INFO(get_logger(), "No channels parameter found, loading single channel from legacy parameters");
        
        declare_parameter("image_topic", "/sensors/cam_front/image_raw");
        declare_parameter("inference_topic", "/perception/primary_object_detection/detections");
        declare_parameter("output_topic", "/visualization/rendered_image");
        declare_parameter("camera_id", "cam_front");
        declare_parameter("enabled", true);
        
        RenderChannel channel;
        channel.camera_id = get_parameter("camera_id").as_string();
        channel.image_topic = get_parameter("image_topic").as_string();
        channel.inference_topic = get_parameter("inference_topic").as_string();
        channel.output_topic = get_parameter("output_topic").as_string();
        channel.enabled = get_parameter("enabled").as_bool();
        
        channels_[channel.camera_id] = channel;
        return;
    }
    
    for (const auto& camera_id : channel_ids) {
        RenderChannel channel;
        channel.camera_id = camera_id;
        
        std::string prefix = "channels." + camera_id;
        
        declare_parameter(prefix + ".image_topic", "/sensors/" + camera_id + "/image_raw");
        declare_parameter(prefix + ".inference_topic", "/perception/" + camera_id + "/detections");
        declare_parameter(prefix + ".output_topic", "/visualization/" + camera_id + "/rendered");
        declare_parameter(prefix + ".enabled", true);
        
        channel.image_topic = get_parameter(prefix + ".image_topic").as_string();
        channel.inference_topic = get_parameter(prefix + ".inference_topic").as_string();
        channel.output_topic = get_parameter(prefix + ".output_topic").as_string();
        channel.enabled = get_parameter(prefix + ".enabled").as_bool();
        
        channels_[camera_id] = channel;
        RCLCPP_INFO(get_logger(), "Loaded channel config: %s -> %s", 
                    channel.image_topic.c_str(), channel.output_topic.c_str());
    }
}

void VisualizationRendererNode::initialize_renderers()
{
    renderer_manager_ = std::make_shared<RendererManager>();
    renderer_manager_->initialize(render_config_);
    
    if (get_parameter("detection.enabled").as_bool()) {
        auto detection_renderer = std::make_shared<DetectionRenderer>();
        renderer_manager_->register_renderer(detection_renderer);
    }
    
    if (get_parameter("pose.enabled").as_bool()) {
        auto pose_renderer = std::make_shared<PoseRenderer>();
        renderer_manager_->register_renderer(pose_renderer);
    }
    
    if (get_parameter("overlay.enabled").as_bool()) {
        auto overlay_renderer = std::make_shared<OverlayRenderer>();
        renderer_manager_->register_renderer(overlay_renderer);
    }
    
    if (get_parameter("roi.enabled").as_bool()) {
        auto roi_renderer = std::make_shared<RoiRenderer>();
        renderer_manager_->register_renderer(roi_renderer);
    }
    
    RCLCPP_INFO(get_logger(), "Initialized %zu renderers", renderer_manager_->renderer_count());
}

void VisualizationRendererNode::setup_subscribers_and_publishers()
{
    for (auto& pair : channels_) {
        const std::string& camera_id = pair.first;
        RenderChannel& channel = pair.second;
        
        if (!channel.enabled) {
            RCLCPP_INFO(get_logger(), "Channel %s is disabled, skipping", camera_id.c_str());
            continue;
        }
        
        channel.image_sub = create_subscription<sensor_msgs::msg::Image>(
            channel.image_topic, 10,
            [this, camera_id](const sensor_msgs::msg::Image::SharedPtr msg) {
                image_callback(camera_id, msg);
            });
        
        channel.inference_sub = create_subscription<message::msg::InferenceResult>(
            channel.inference_topic, 10,
            [this, camera_id](const message::msg::InferenceResult::SharedPtr msg) {
                inference_callback(camera_id, msg);
            });
        
        channel.rendered_pub = create_publisher<sensor_msgs::msg::Image>(
            channel.output_topic, 10);
        
        RCLCPP_INFO(get_logger(), "Channel %s: subscribed to %s, %s; publishing to %s",
                    camera_id.c_str(), channel.image_topic.c_str(),
                    channel.inference_topic.c_str(), channel.output_topic.c_str());
    }
    
    gps_sub_ = create_subscription<sensor_msgs::msg::NavSatFix>(
        gps_topic_, 10,
        std::bind(&VisualizationRendererNode::gps_callback, this, std::placeholders::_1));
    
    alert_sub_ = create_subscription<message::msg::Alert>(
        alert_topic_, 10,
        std::bind(&VisualizationRendererNode::alert_callback, this, std::placeholders::_1));
    
    diagnostic_pub_ = create_publisher<diagnostic_msgs::msg::DiagnosticArray>(
        "/system/renderer_status", 10);
}

void VisualizationRendererNode::setup_timers()
{
    diagnostic_timer_ = create_wall_timer(
        1s, std::bind(&VisualizationRendererNode::publish_diagnostics, this));
    
    fps_timer_ = create_wall_timer(
        1s, std::bind(&VisualizationRendererNode::update_fps, this));
}

void VisualizationRendererNode::image_callback(const std::string& camera_id, 
                                                const sensor_msgs::msg::Image::SharedPtr msg)
{
    auto it = channels_.find(camera_id);
    if (it == channels_.end()) {
        return;
    }
    
    it->second.latest_image = msg;
    process_rendering(camera_id);
    it->second.frame_count++;
    frame_count_++;
}

void VisualizationRendererNode::inference_callback(const std::string& camera_id,
                                                    const message::msg::InferenceResult::SharedPtr msg)
{
    auto it = channels_.find(camera_id);
    if (it == channels_.end()) {
        return;
    }
    
    it->second.latest_inference = msg;
}

void VisualizationRendererNode::gps_callback(const sensor_msgs::msg::NavSatFix::SharedPtr msg)
{
    latest_gps_ = msg;
}

void VisualizationRendererNode::alert_callback(const message::msg::Alert::SharedPtr msg)
{
    latest_alert_ = msg;
    
    auto overlay_renderer = renderer_manager_->get_renderer_as<OverlayRenderer>("overlay");
    if (overlay_renderer) {
        overlay_renderer->add_alert(*msg);
    }
}

void VisualizationRendererNode::process_rendering(const std::string& camera_id)
{
    auto it = channels_.find(camera_id);
    if (it == channels_.end()) {
        return;
    }
    
    RenderChannel& channel = it->second;
    
    if (!channel.latest_image) {
        return;
    }
    
    cv_bridge::CvImagePtr cv_ptr;
    try {
        cv_ptr = cv_bridge::toCvCopy(channel.latest_image, sensor_msgs::image_encodings::BGR8);
    } catch (cv_bridge::Exception& e) {
        RCLCPP_ERROR(get_logger(), "cv_bridge exception for channel %s: %s", 
                    camera_id.c_str(), e.what());
        return;
    }
    
    cv::Mat rendered_image = cv_ptr->image.clone();
    
    RenderContext context(rendered_image);
    context.inference_result = channel.latest_inference;
    context.gps_data = latest_gps_;
    context.latest_alert = latest_alert_;
    context.timestamp = channel.latest_image->header.stamp;
    context.source_sensor_id = camera_id;
    context.fps = channel.fps;
    context.config = render_config_;
    
    renderer_manager_->render_all(context);
    
    sensor_msgs::msg::Image::SharedPtr rendered_msg = cv_bridge::CvImage(
        channel.latest_image->header, sensor_msgs::image_encodings::BGR8, rendered_image).toImageMsg();
    
    channel.rendered_pub->publish(*rendered_msg);
}

void VisualizationRendererNode::publish_diagnostics()
{
    auto msg = diagnostic_msgs::msg::DiagnosticArray();
    msg.header.stamp = now();
    
    auto status = diagnostic_msgs::msg::DiagnosticStatus();
    status.name = "visualization_renderer/status";
    status.level = diagnostic_msgs::msg::DiagnosticStatus::OK;
    status.message = "Visualization renderer is working normally";
    
    status.values.push_back(diagnostic_msgs::msg::KeyValue());
    status.values.back().key = "total_fps";
    status.values.back().value = std::to_string(current_fps_);
    
    status.values.push_back(diagnostic_msgs::msg::KeyValue());
    status.values.back().key = "channel_count";
    status.values.back().value = std::to_string(channels_.size());
    
    status.values.push_back(diagnostic_msgs::msg::KeyValue());
    status.values.back().key = "renderer_count";
    status.values.back().value = std::to_string(renderer_manager_->renderer_count());
    
    for (const auto& pair : channels_) {
        std::string prefix = "channel_" + pair.first;
        status.values.push_back(diagnostic_msgs::msg::KeyValue());
        status.values.back().key = prefix + "_fps";
        status.values.back().value = std::to_string(pair.second.fps);
        
        status.values.push_back(diagnostic_msgs::msg::KeyValue());
        status.values.back().key = prefix + "_enabled";
        status.values.back().value = pair.second.enabled ? "true" : "false";
    }
    
    auto stats = renderer_manager_->get_all_stats();
    for (const auto& [name, stat] : stats) {
        status.values.push_back(diagnostic_msgs::msg::KeyValue());
        status.values.back().key = name + "_avg_time_ms";
        status.values.back().value = std::to_string(stat.avg_render_time_ms);
    }
    
    msg.status.push_back(status);
    diagnostic_pub_->publish(msg);
}

void VisualizationRendererNode::update_fps()
{
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(now - last_fps_time_);
    
    if (duration.count() > 0) {
        current_fps_ = static_cast<double>(frame_count_) / duration.count();
        frame_count_ = 0;
        last_fps_time_ = now;
    }
    
    for (auto& pair : channels_) {
        RenderChannel& channel = pair.second;
        auto channel_duration = std::chrono::duration_cast<std::chrono::seconds>(
            now - channel.last_fps_time);
        
        if (channel_duration.count() > 0) {
            channel.fps = static_cast<double>(channel.frame_count) / channel_duration.count();
            channel.frame_count = 0;
            channel.last_fps_time = now;
        }
    }
}

void VisualizationRendererNode::load_config_from_yaml(const std::string& config_path)
{
    try {
        YAML::Node config = YAML::LoadFile(config_path);
        
        if (config["colors"]) {
            const auto& colors = config["colors"];
            
            if (colors["default"]) {
                render_config_.default_color.r = colors["default"]["r"].as<int>();
                render_config_.default_color.g = colors["default"]["g"].as<int>();
                render_config_.default_color.b = colors["default"]["b"].as<int>();
            }
            
            if (colors["classes"]) {
                for (const auto& cls : colors["classes"]) {
                    std::string name = cls.first.as<std::string>();
                    ColorConfig color;
                    color.r = cls.second["r"].as<int>();
                    color.g = cls.second["g"].as<int>();
                    color.b = cls.second["b"].as<int>();
                    render_config_.class_colors[name] = color;
                }
            }
        }
        
        RCLCPP_INFO(get_logger(), "Loaded config from: %s", config_path.c_str());
    } catch (const YAML::Exception& e) {
        RCLCPP_WARN(get_logger(), "Failed to load config file: %s, using defaults", e.what());
    }
}

}

int main(int argc, char* argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<render::VisualizationRendererNode>());
    rclcpp::shutdown();
    return 0;
}
