#ifndef RENDER__BASE_RENDERER_HPP_
#define RENDER__BASE_RENDERER_HPP_

#include <string>
#include <memory>
#include <chrono>
#include <opencv2/opencv.hpp>

#include "render/render_types.hpp"
#include "render/render_context.hpp"

namespace render
{

class BaseRenderer
{
public:
    using Ptr = std::shared_ptr<BaseRenderer>;
    
    explicit BaseRenderer(const std::string& name);
    virtual ~BaseRenderer() = default;
    
    virtual bool initialize(const RenderConfig& config) = 0;
    
    virtual void render(RenderContext& context) = 0;
    
    virtual void update_config(const RenderConfig& config);
    
    void set_enabled(bool enabled) { enabled_ = enabled; }
    bool is_enabled() const { return enabled_; }
    
    const std::string& get_name() const { return name_; }
    
    virtual int get_priority() const { return 100; }
    
    RendererStats get_stats() const { return stats_; }
    
    void reset_stats() { stats_ = RendererStats(); }

protected:
    void draw_text(cv::Mat& image, const std::string& text,
                   const cv::Point& position, const cv::Scalar& color,
                   double font_scale = 0.5, int thickness = 1,
                   bool with_background = false);
    
    void draw_rectangle(cv::Mat& image, const cv::Rect& rect,
                        const cv::Scalar& color, int thickness = 2);
    
    void draw_filled_rectangle(cv::Mat& image, const cv::Rect& rect,
                               const cv::Scalar& color, double alpha = 0.3);
    
    void draw_circle(cv::Mat& image, const cv::Point& center, int radius,
                     const cv::Scalar& color, int thickness = -1);
    
    void draw_line(cv::Mat& image, const cv::Point& pt1, const cv::Point& pt2,
                   const cv::Scalar& color, int thickness = 1);
    
    cv::Scalar get_class_color(const std::string& class_name) const;
    
    std::string format_confidence(float confidence, int precision = 2) const;
    
    std::string format_timestamp(const rclcpp::Time& timestamp,
                                  const std::string& format = "%Y-%m-%d %H:%M:%S") const;
    
    cv::Rect get_text_bounding_box(const std::string& text, double font_scale, int thickness) const;
    
    void start_timing();
    double stop_timing();

    std::string name_;
    bool enabled_;
    RenderConfig config_;
    RendererStats stats_;
    std::chrono::steady_clock::time_point render_start_time_;
};

}

#endif
