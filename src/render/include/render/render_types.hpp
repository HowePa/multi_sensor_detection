#ifndef RENDER__RENDER_TYPES_HPP_
#define RENDER__RENDER_TYPES_HPP_

#include <string>
#include <map>
#include <opencv2/opencv.hpp>

namespace render
{

struct ColorConfig
{
    int r;
    int g;
    int b;
    
    ColorConfig() : r(255), g(255), b(255) {}
    ColorConfig(int r_, int g_, int b_) : r(r_), g(g_), b(b_) {}
    
    cv::Scalar to_cv_scalar() const 
    { 
        return cv::Scalar(b, g, r); 
    }
    
    static ColorConfig from_cv_scalar(const cv::Scalar& s)
    {
        return ColorConfig(static_cast<int>(s[2]), static_cast<int>(s[1]), static_cast<int>(s[0]));
    }
};

struct BoundingBoxConfig
{
    bool enabled;
    int line_width;
    bool fill;
    double fill_alpha;
    
    BoundingBoxConfig()
        : enabled(true)
        , line_width(2)
        , fill(false)
        , fill_alpha(0.3)
    {}
};

struct LabelConfig
{
    bool enabled;
    double font_scale;
    int font_thickness;
    bool show_confidence;
    bool show_track_id;
    int background_padding;
    
    LabelConfig()
        : enabled(true)
        , font_scale(0.6)
        , font_thickness(2)
        , show_confidence(true)
        , show_track_id(false)
        , background_padding(5)
    {}
};

struct SkeletonConfig
{
    bool enabled;
    int line_width;
    bool show_keypoints;
    int keypoint_radius;
    bool show_keypoint_ids;
    
    SkeletonConfig()
        : enabled(true)
        , line_width(2)
        , show_keypoints(true)
        , keypoint_radius(4)
        , show_keypoint_ids(false)
    {}
};

struct TimestampConfig
{
    bool enabled;
    std::string format;
    int position_x;
    int position_y;
    
    TimestampConfig()
        : enabled(true)
        , format("%Y-%m-%d %H:%M:%S")
        , position_x(10)
        , position_y(30)
    {}
};

struct FpsConfig
{
    bool enabled;
    int position_x;
    int position_y;
    
    FpsConfig()
        : enabled(true)
        , position_x(10)
        , position_y(60)
    {}
};

struct GpsConfig
{
    bool enabled;
    int position_x;
    int position_y;
    bool show_altitude;
    
    GpsConfig()
        : enabled(true)
        , position_x(10)
        , position_y(90)
        , show_altitude(true)
    {}
};

struct AlertOverlayConfig
{
    bool enabled;
    int max_display;
    int display_duration_s;
    int position_x;
    int position_y;
    int line_height;
    
    AlertOverlayConfig()
        : enabled(true)
        , max_display(5)
        , display_duration_s(30)
        , position_x(10)
        , position_y(120)
        , line_height(25)
    {}
};

struct StatisticsConfig
{
    bool enabled;
    int position_x;
    int position_y;
    
    StatisticsConfig()
        : enabled(true)
        , position_x(10)
        , position_y(150)
    {}
};

struct RoiConfig
{
    bool enabled;
    int line_width;
    bool show_labels;
    double alpha;
    
    RoiConfig()
        : enabled(true)
        , line_width(2)
        , show_labels(true)
        , alpha(0.5)
    {}
};

struct RenderConfig
{
    BoundingBoxConfig bounding_box;
    LabelConfig label;
    SkeletonConfig skeleton;
    TimestampConfig timestamp;
    FpsConfig fps;
    GpsConfig gps;
    AlertOverlayConfig alert_overlay;
    StatisticsConfig statistics;
    RoiConfig roi;
    
    std::map<std::string, ColorConfig> class_colors;
    ColorConfig default_color;
    
    RenderConfig()
        : default_color(255, 255, 255)
    {
        class_colors["person"] = ColorConfig(0, 255, 0);
        class_colors["car"] = ColorConfig(255, 0, 0);
        class_colors["truck"] = ColorConfig(0, 0, 255);
        class_colors["bicycle"] = ColorConfig(255, 255, 0);
        class_colors["motorcycle"] = ColorConfig(255, 0, 255);
        class_colors["bus"] = ColorConfig(0, 255, 255);
    }
};

struct RendererStats
{
    int render_count;
    double total_render_time_ms;
    double avg_render_time_ms;
    int frames_rendered;
    
    RendererStats()
        : render_count(0)
        , total_render_time_ms(0.0)
        , avg_render_time_ms(0.0)
        , frames_rendered(0)
    {}
    
    void update(double render_time_ms)
    {
        render_count++;
        total_render_time_ms += render_time_ms;
        avg_render_time_ms = total_render_time_ms / render_count;
    }
};

}

#endif
