#ifndef RENDER__DETECTION_RENDERER_HPP_
#define RENDER__DETECTION_RENDERER_HPP_

#include "render/base_renderer.hpp"
#include <vision_msgs/msg/detection2_d.hpp>

namespace render
{

class DetectionRenderer : public BaseRenderer
{
public:
    DetectionRenderer();
    ~DetectionRenderer() override = default;
    
    bool initialize(const RenderConfig& config) override;
    void render(RenderContext& context) override;
    int get_priority() const override { return 10; }

private:
    void draw_bounding_box(cv::Mat& image,
                           const vision_msgs::msg::Detection2D& detection,
                           const std::string& class_name,
                           float confidence);
    
    void draw_label(cv::Mat& image,
                    const cv::Rect& bbox,
                    const std::string& class_name,
                    float confidence);
    
    void draw_track_id(cv::Mat& image,
                       const cv::Rect& bbox,
                       int track_id);
    
    cv::Rect get_bounding_rect(const vision_msgs::msg::Detection2D& detection) const;
};

}

#endif
