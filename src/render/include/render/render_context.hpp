#ifndef RENDER__RENDER_CONTEXT_HPP_
#define RENDER__RENDER_CONTEXT_HPP_

#include <rclcpp/time.hpp>
#include <cv_bridge/cv_bridge.h>
#include <message/msg/inference_result.hpp>
#include <message/msg/alert.hpp>
#include <sensor_msgs/msg/nav_sat_fix.hpp>
#include <opencv2/opencv.hpp>
#include <memory>
#include <string>

#include "render/render_types.hpp"

namespace render
{

struct RenderContext
{
    cv::Mat& image;
    
    message::msg::InferenceResult::ConstSharedPtr inference_result;
    sensor_msgs::msg::NavSatFix::ConstSharedPtr gps_data;
    message::msg::Alert::ConstSharedPtr latest_alert;
    
    std::string source_sensor_id;
    rclcpp::Time timestamp;
    
    RenderConfig config;
    
    double fps;
    int detection_count;
    int pose_count;
    
    RenderContext(cv::Mat& img)
        : image(img)
        , fps(0.0)
        , detection_count(0)
        , pose_count(0)
    {}
    
    bool has_inference() const { return inference_result != nullptr; }
    bool has_gps() const { return gps_data != nullptr; }
    bool has_alert() const { return latest_alert != nullptr; }
    bool has_detections() const { return has_inference() && detection_count > 0; }
    bool has_poses() const { return has_inference() && pose_count > 0; }
};

using RenderContextPtr = std::shared_ptr<RenderContext>;
using RenderContextConstPtr = std::shared_ptr<const RenderContext>;

}

#endif
