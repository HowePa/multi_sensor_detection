#ifndef RENDER__OVERLAY_RENDERER_HPP_
#define RENDER__OVERLAY_RENDERER_HPP_

#include "render/base_renderer.hpp"
#include <message/msg/alert.hpp>
#include <deque>

namespace render
{

class OverlayRenderer : public BaseRenderer
{
public:
    OverlayRenderer();
    ~OverlayRenderer() override = default;
    
    bool initialize(const RenderConfig& config) override;
    void render(RenderContext& context) override;
    int get_priority() const override { return 100; }
    
    void add_alert(const message::msg::Alert& alert);
    void clear_alerts();

private:
    void draw_timestamp(cv::Mat& image, const rclcpp::Time& timestamp);
    void draw_fps(cv::Mat& image, double fps);
    void draw_gps(cv::Mat& image, const sensor_msgs::msg::NavSatFix& gps);
    void draw_alerts(cv::Mat& image);
    void draw_statistics(cv::Mat& image, const RenderContext& context);
    void draw_source_info(cv::Mat& image, const std::string& sensor_id);
    
    void cleanup_old_alerts();
    cv::Scalar get_alert_color(uint8_t level) const;
    
    std::deque<message::msg::Alert> active_alerts_;
    std::map<std::string, rclcpp::Time> alert_timestamps_;
};

}

#endif
