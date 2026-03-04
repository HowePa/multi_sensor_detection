#include "render/roi_renderer.hpp"

namespace render
{

RoiRenderer::RoiRenderer()
    : BaseRenderer("roi")
{
}

bool RoiRenderer::initialize(const RenderConfig& config)
{
    config_ = config;
    enabled_ = true;
    return true;
}

void RoiRenderer::render(RenderContext& context)
{
    if (!enabled_ || roi_regions_.empty()) {
        return;
    }
    
    start_timing();
    
    for (const auto& roi : roi_regions_) {
        draw_roi(context.image, roi);
    }
    
    stop_timing();
}

void RoiRenderer::draw_roi(cv::Mat& image, const ROIRegion& roi)
{
    if (roi.filled) {
        draw_filled_rectangle(image, roi.rect, roi.color, roi.alpha);
    }
    
    draw_rectangle(image, roi.rect, roi.color, config_.roi.line_width);
    
    if (config_.roi.show_labels && !roi.label.empty()) {
        draw_roi_label(image, roi);
    }
}

void RoiRenderer::draw_roi_label(cv::Mat& image, const ROIRegion& roi)
{
    int baseline = 0;
    cv::Size text_size = cv::getTextSize(roi.label, cv::FONT_HERSHEY_SIMPLEX,
                                          0.5, 1, &baseline);
    
    cv::Point position(roi.rect.x, roi.rect.y - 5);
    
    if (position.y < text_size.height + 5) {
        position.y = roi.rect.y + roi.rect.height + text_size.height + 5;
    }
    
    draw_text(image, roi.label, position, roi.color, 0.5, 1, true);
}

void RoiRenderer::add_roi(const std::string& id, const cv::Rect& rect,
                           const cv::Scalar& color, const std::string& label)
{
    ROIRegion roi;
    roi.id = id;
    roi.rect = rect;
    roi.color = color;
    roi.label = label;
    roi.filled = false;
    roi.alpha = config_.roi.alpha;
    
    add_roi(roi);
}

void RoiRenderer::add_roi(const ROIRegion& roi)
{
    roi_map_[roi.id] = roi;
    
    roi_regions_.clear();
    roi_regions_.reserve(roi_map_.size());
    for (const auto& pair : roi_map_) {
        roi_regions_.push_back(pair.second);
    }
}

void RoiRenderer::remove_roi(const std::string& id)
{
    auto it = roi_map_.find(id);
    if (it != roi_map_.end()) {
        roi_map_.erase(it);
        
        roi_regions_.clear();
        roi_regions_.reserve(roi_map_.size());
        for (const auto& pair : roi_map_) {
            roi_regions_.push_back(pair.second);
        }
    }
}

void RoiRenderer::clear_rois()
{
    roi_map_.clear();
    roi_regions_.clear();
}

bool RoiRenderer::has_roi(const std::string& id) const
{
    return roi_map_.find(id) != roi_map_.end();
}

std::vector<ROIRegion> RoiRenderer::get_rois() const
{
    return roi_regions_;
}

}
