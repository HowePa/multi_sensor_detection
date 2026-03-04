#include "render/base_renderer.hpp"
#include <sstream>
#include <iomanip>
#include <ctime>

namespace render
{

BaseRenderer::BaseRenderer(const std::string& name)
    : name_(name)
    , enabled_(true)
{
}

void BaseRenderer::update_config(const RenderConfig& config)
{
    config_ = config;
}

void BaseRenderer::draw_text(cv::Mat& image, const std::string& text,
                              const cv::Point& position, const cv::Scalar& color,
                              double font_scale, int thickness,
                              bool with_background)
{
    if (image.empty() || text.empty()) {
        return;
    }
    
    if (with_background) {
        int baseline = 0;
        cv::Size text_size = cv::getTextSize(text, cv::FONT_HERSHEY_SIMPLEX, 
                                              font_scale, thickness, &baseline);
        cv::Point bg_tl(position.x, position.y - text_size.height);
        cv::Point bg_br(position.x + text_size.width, position.y + baseline);
        
        cv::rectangle(image, bg_tl, bg_br, cv::Scalar(0, 0, 0), cv::FILLED);
    }
    
    cv::putText(image, text, position, cv::FONT_HERSHEY_SIMPLEX, 
                font_scale, color, thickness);
}

void BaseRenderer::draw_rectangle(cv::Mat& image, const cv::Rect& rect,
                                   const cv::Scalar& color, int thickness)
{
    if (image.empty()) {
        return;
    }
    
    cv::rectangle(image, rect.tl(), rect.br(), color, thickness);
}

void BaseRenderer::draw_filled_rectangle(cv::Mat& image, const cv::Rect& rect,
                                          const cv::Scalar& color, double alpha)
{
    if (image.empty()) {
        return;
    }
    
    cv::Mat overlay = image(rect).clone();
    cv::rectangle(overlay, cv::Point(0, 0), 
                  cv::Point(rect.width, rect.height), color, cv::FILLED);
    cv::addWeighted(overlay, alpha, image(rect), 1.0 - alpha, 0, image(rect));
}

void BaseRenderer::draw_circle(cv::Mat& image, const cv::Point& center, int radius,
                                const cv::Scalar& color, int thickness)
{
    if (image.empty()) {
        return;
    }
    
    cv::circle(image, center, radius, color, thickness);
}

void BaseRenderer::draw_line(cv::Mat& image, const cv::Point& pt1, const cv::Point& pt2,
                              const cv::Scalar& color, int thickness)
{
    if (image.empty()) {
        return;
    }
    
    cv::line(image, pt1, pt2, color, thickness);
}

cv::Scalar BaseRenderer::get_class_color(const std::string& class_name) const
{
    auto it = config_.class_colors.find(class_name);
    if (it != config_.class_colors.end()) {
        return it->second.to_cv_scalar();
    }
    return config_.default_color.to_cv_scalar();
}

std::string BaseRenderer::format_confidence(float confidence, int precision) const
{
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(precision) << (confidence * 100.0f) << "%";
    return ss.str();
}

std::string BaseRenderer::format_timestamp(const rclcpp::Time& timestamp,
                                            const std::string& format) const
{
    auto time_t_val = static_cast<time_t>(timestamp.seconds());
    std::tm tm_val;
    localtime_r(&time_t_val, &tm_val);
    
    std::ostringstream ss;
    ss << std::put_time(&tm_val, format.c_str());
    return ss.str();
}

cv::Rect BaseRenderer::get_text_bounding_box(const std::string& text, 
                                              double font_scale, int thickness) const
{
    int baseline = 0;
    cv::Size text_size = cv::getTextSize(text, cv::FONT_HERSHEY_SIMPLEX, 
                                          font_scale, thickness, &baseline);
    return cv::Rect(0, 0, text_size.width, text_size.height + baseline);
}

void BaseRenderer::start_timing()
{
    render_start_time_ = std::chrono::steady_clock::now();
}

double BaseRenderer::stop_timing()
{
    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - render_start_time_);
    double ms = duration.count() / 1000.0;
    stats_.update(ms);
    return ms;
}

}
