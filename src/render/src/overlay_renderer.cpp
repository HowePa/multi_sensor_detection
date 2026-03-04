#include "render/overlay_renderer.hpp"
#include <rclcpp/clock.hpp>
#include <sstream>
#include <iomanip>

namespace render
{

OverlayRenderer::OverlayRenderer()
    : BaseRenderer("overlay")
{
}

bool OverlayRenderer::initialize(const RenderConfig& config)
{
    config_ = config;
    enabled_ = true;
    return true;
}

void OverlayRenderer::render(RenderContext& context)
{
    if (!enabled_) {
        return;
    }
    
    start_timing();
    
    if (config_.timestamp.enabled) {
        draw_timestamp(context.image, context.timestamp);
    }
    
    if (config_.fps.enabled && context.fps > 0) {
        draw_fps(context.image, context.fps);
    }
    
    if (config_.gps.enabled && context.has_gps()) {
        draw_gps(context.image, *context.gps_data);
    }
    
    if (config_.alert_overlay.enabled) {
        draw_alerts(context.image);
    }
    
    if (config_.statistics.enabled) {
        draw_statistics(context.image, context);
    }
    
    if (!context.source_sensor_id.empty()) {
        draw_source_info(context.image, context.source_sensor_id);
    }
    
    stop_timing();
}

void OverlayRenderer::draw_timestamp(cv::Mat& image, const rclcpp::Time& timestamp)
{
    if (timestamp.nanoseconds() == 0) {
        return;
    }
    
    std::string time_str = format_timestamp(timestamp, config_.timestamp.format);
    
    cv::Point position(config_.timestamp.position_x, config_.timestamp.position_y);
    draw_text(image, time_str, position, cv::Scalar(255, 255, 255), 0.6, 2, true);
}

void OverlayRenderer::draw_fps(cv::Mat& image, double fps)
{
    std::ostringstream ss;
    ss << "FPS: " << std::fixed << std::setprecision(1) << fps;
    
    cv::Point position(config_.fps.position_x, config_.fps.position_y);
    
    cv::Scalar color = fps < 15.0 ? cv::Scalar(0, 0, 255) : cv::Scalar(0, 255, 0);
    draw_text(image, ss.str(), position, color, 0.6, 2, true);
}

void OverlayRenderer::draw_gps(cv::Mat& image, const sensor_msgs::msg::NavSatFix& gps)
{
    std::ostringstream ss;
    ss << "GPS: " << std::fixed << std::setprecision(6)
       << gps.latitude << ", " << gps.longitude;
    
    if (config_.gps.show_altitude) {
        ss << " Alt: " << std::setprecision(1) << gps.altitude << "m";
    }
    
    cv::Point position(config_.gps.position_x, config_.gps.position_y);
    draw_text(image, ss.str(), position, cv::Scalar(255, 255, 255), 0.5, 1, true);
}

void OverlayRenderer::draw_alerts(cv::Mat& image)
{
    cleanup_old_alerts();
    
    if (active_alerts_.empty()) {
        return;
    }
    
    int y = config_.alert_overlay.position_y;
    int count = 0;
    
    for (const auto& alert : active_alerts_) {
        if (count >= config_.alert_overlay.max_display) {
            break;
        }
        
        std::string alert_text = "[" + alert.category + "] " + alert.description;
        cv::Scalar color = get_alert_color(alert.level);
        
        cv::Point position(config_.alert_overlay.position_x, y);
        draw_text(image, alert_text, position, color, 0.6, 2, true);
        
        y += config_.alert_overlay.line_height;
        count++;
    }
}

void OverlayRenderer::draw_statistics(cv::Mat& image, const RenderContext& context)
{
    std::ostringstream ss;
    ss << "Detections: " << context.detection_count 
       << " | Poses: " << context.pose_count;
    
    cv::Point position(config_.statistics.position_x, config_.statistics.position_y);
    draw_text(image, ss.str(), position, cv::Scalar(255, 255, 255), 0.5, 1, true);
}

void OverlayRenderer::draw_source_info(cv::Mat& image, const std::string& sensor_id)
{
    std::string info = "Source: " + sensor_id;
    
    int img_width = image.cols;
    int baseline = 0;
    cv::Size text_size = cv::getTextSize(info, cv::FONT_HERSHEY_SIMPLEX, 0.5, 1, &baseline);
    
    cv::Point position(img_width - text_size.width - 10, 30);
    draw_text(image, info, position, cv::Scalar(255, 255, 255), 0.5, 1, true);
}

void OverlayRenderer::add_alert(const message::msg::Alert& alert)
{
    active_alerts_.push_back(alert);
    alert_timestamps_[alert.alert_id] = rclcpp::Time(alert.header.stamp);
    
    while (active_alerts_.size() > static_cast<size_t>(config_.alert_overlay.max_display * 2)) {
        alert_timestamps_.erase(active_alerts_.front().alert_id);
        active_alerts_.pop_front();
    }
}

void OverlayRenderer::clear_alerts()
{
    active_alerts_.clear();
    alert_timestamps_.clear();
}

void OverlayRenderer::cleanup_old_alerts()
{
    rclcpp::Clock::SharedPtr clock = std::make_shared<rclcpp::Clock>(RCL_SYSTEM_TIME);
    rclcpp::Time now = clock->now();
    
    auto it = active_alerts_.begin();
    while (it != active_alerts_.end()) {
        auto time_it = alert_timestamps_.find(it->alert_id);
        if (time_it != alert_timestamps_.end()) {
            double age = (now - time_it->second).seconds();
            if (age > config_.alert_overlay.display_duration_s) {
                alert_timestamps_.erase(time_it);
                it = active_alerts_.erase(it);
                continue;
            }
        }
        ++it;
    }
}

cv::Scalar OverlayRenderer::get_alert_color(uint8_t level) const
{
    switch (level) {
        case 0: return cv::Scalar(255, 255, 255);
        case 1: return cv::Scalar(0, 255, 255);
        case 2: return cv::Scalar(0, 165, 255);
        case 3: return cv::Scalar(0, 0, 255);
        default: return cv::Scalar(255, 255, 255);
    }
}

}
