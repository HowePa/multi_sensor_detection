#include "render/detection_renderer.hpp"
#include <sstream>

namespace render
{

DetectionRenderer::DetectionRenderer()
    : BaseRenderer("detection")
{
}

bool DetectionRenderer::initialize(const RenderConfig& config)
{
    config_ = config;
    enabled_ = true;
    return true;
}

void DetectionRenderer::render(RenderContext& context)
{
    if (!enabled_ || !context.has_inference()) {
        return;
    }
    
    start_timing();
    
    const auto& detections = context.inference_result->detections.detections;
    
    for (const auto& detection : detections) {
        if (detection.results.empty()) {
            continue;
        }
        
        std::string class_name = detection.results[0].hypothesis.class_id;
        float confidence = detection.results[0].hypothesis.score;
        
        if (config_.bounding_box.enabled) {
            draw_bounding_box(context.image, detection, class_name, confidence);
        }
        
        if (config_.label.enabled) {
            cv::Rect bbox = get_bounding_rect(detection);
            draw_label(context.image, bbox, class_name, confidence);
        }
    }
    
    context.detection_count = static_cast<int>(detections.size());
    
    stop_timing();
}

void DetectionRenderer::draw_bounding_box(cv::Mat& image,
                                           const vision_msgs::msg::Detection2D& detection,
                                           const std::string& class_name,
                                           float confidence)
{
    cv::Rect bbox = get_bounding_rect(detection);
    
    cv::Scalar color = get_class_color(class_name);
    
    if (config_.bounding_box.fill) {
        draw_filled_rectangle(image, bbox, color, config_.bounding_box.fill_alpha);
    }
    
    draw_rectangle(image, bbox, color, config_.bounding_box.line_width);
}

void DetectionRenderer::draw_label(cv::Mat& image,
                                    const cv::Rect& bbox,
                                    const std::string& class_name,
                                    float confidence)
{
    std::ostringstream label_ss;
    label_ss << class_name;
    
    if (config_.label.show_confidence) {
        label_ss << " " << format_confidence(confidence);
    }
    
    std::string label = label_ss.str();
    
    int baseline = 0;
    cv::Size text_size = cv::getTextSize(label, cv::FONT_HERSHEY_SIMPLEX,
                                          config_.label.font_scale,
                                          config_.label.font_thickness, &baseline);
    
    int label_x = bbox.x;
    int label_y = bbox.y - config_.label.background_padding;
    
    if (label_y < text_size.height + config_.label.background_padding) {
        label_y = bbox.y + bbox.height + text_size.height + config_.label.background_padding;
    }
    
    cv::Point bg_tl(label_x - config_.label.background_padding,
                    label_y - text_size.height - config_.label.background_padding);
    cv::Point bg_br(label_x + text_size.width + config_.label.background_padding,
                    label_y + baseline + config_.label.background_padding);
    
    cv::Scalar color = get_class_color(class_name);
    cv::rectangle(image, bg_tl, bg_br, cv::Scalar(0, 0, 0), cv::FILLED);
    
    cv::putText(image, label, cv::Point(label_x, label_y),
                cv::FONT_HERSHEY_SIMPLEX, config_.label.font_scale,
                color, config_.label.font_thickness);
}

void DetectionRenderer::draw_track_id(cv::Mat& image,
                                       const cv::Rect& bbox,
                                       int track_id)
{
    if (!config_.label.show_track_id) {
        return;
    }
    
    std::string track_text = "ID:" + std::to_string(track_id);
    
    cv::Point position(bbox.x + bbox.width + 5, bbox.y + 15);
    draw_text(image, track_text, position, cv::Scalar(255, 255, 0),
              config_.label.font_scale, config_.label.font_thickness, true);
}

cv::Rect DetectionRenderer::get_bounding_rect(const vision_msgs::msg::Detection2D& detection) const
{
    int x = static_cast<int>(detection.bbox.center.position.x - detection.bbox.size_x / 2.0);
    int y = static_cast<int>(detection.bbox.center.position.y - detection.bbox.size_y / 2.0);
    int width = static_cast<int>(detection.bbox.size_x);
    int height = static_cast<int>(detection.bbox.size_y);
    
    return cv::Rect(x, y, width, height);
}

}
