#ifndef RENDER__ROI_RENDERER_HPP_
#define RENDER__ROI_RENDERER_HPP_

#include "render/base_renderer.hpp"
#include <vector>
#include <map>

namespace render
{

struct ROIRegion
{
    std::string id;
    cv::Rect rect;
    cv::Scalar color;
    std::string label;
    bool filled;
    double alpha;
    
    ROIRegion()
        : filled(false)
        , alpha(0.3)
    {}
    
    ROIRegion(const std::string& id_, const cv::Rect& rect_,
              const cv::Scalar& color_, const std::string& label_ = "")
        : id(id_)
        , rect(rect_)
        , color(color_)
        , label(label_)
        , filled(false)
        , alpha(0.3)
    {}
};

class RoiRenderer : public BaseRenderer
{
public:
    RoiRenderer();
    ~RoiRenderer() override = default;
    
    bool initialize(const RenderConfig& config) override;
    void render(RenderContext& context) override;
    int get_priority() const override { return 5; }
    
    void add_roi(const std::string& id, const cv::Rect& rect,
                 const cv::Scalar& color, const std::string& label = "");
    void add_roi(const ROIRegion& roi);
    
    void remove_roi(const std::string& id);
    void clear_rois();
    
    bool has_roi(const std::string& id) const;
    size_t roi_count() const { return roi_regions_.size(); }
    
    std::vector<ROIRegion> get_rois() const;

private:
    void draw_roi(cv::Mat& image, const ROIRegion& roi);
    void draw_roi_label(cv::Mat& image, const ROIRegion& roi);
    
    std::map<std::string, ROIRegion> roi_map_;
    std::vector<ROIRegion> roi_regions_;
};

}

#endif
