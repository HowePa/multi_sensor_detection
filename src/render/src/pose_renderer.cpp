#include "render/pose_renderer.hpp"
#include <cmath>

namespace render
{

PoseRenderer::PoseRenderer()
    : BaseRenderer("pose")
    , skeleton_style_("coco")
{
}

bool PoseRenderer::initialize(const RenderConfig& config)
{
    config_ = config;
    enabled_ = true;
    
    initialize_coco_skeleton();
    
    return true;
}

void PoseRenderer::render(RenderContext& context)
{
    if (!enabled_ || !context.has_inference()) {
        return;
    }
    
    start_timing();
    
    const auto& poses = context.inference_result->poses;
    
    if (poses.empty()) {
        stop_timing();
        return;
    }
    
    if (config_.skeleton.enabled) {
        for (const auto& pose : poses) {
            draw_skeleton(context.image, pose);
        }
    }
    
    if (config_.skeleton.show_keypoints) {
        draw_keypoints(context.image, poses);
    }
    
    context.pose_count = static_cast<int>(poses.size());
    
    stop_timing();
}

void PoseRenderer::draw_keypoints(cv::Mat& image,
                                   const std::vector<message::msg::Pose2D>& poses)
{
    for (const auto& pose : poses) {
        size_t num_keypoints = pose.keypoints_xy.size() / 2;
        for (size_t i = 0; i < num_keypoints; ++i) {
            float x = pose.keypoints_xy[i * 2];
            float y = pose.keypoints_xy[i * 2 + 1];
            float score = (i < pose.keypoint_scores.size()) ? pose.keypoint_scores[i] : 1.0f;
            
            if (score > 0.5) {
                draw_keypoint(image, x, y, score, static_cast<int>(i));
            }
        }
    }
}

void PoseRenderer::draw_skeleton(cv::Mat& image,
                                  const message::msg::Pose2D& pose)
{
    size_t num_keypoints = pose.keypoints_xy.size() / 2;
    
    for (const auto& connection : skeleton_connections_) {
        if (connection.from >= static_cast<int>(num_keypoints) ||
            connection.to >= static_cast<int>(num_keypoints)) {
            continue;
        }
        
        float x1 = pose.keypoints_xy[connection.from * 2];
        float y1 = pose.keypoints_xy[connection.from * 2 + 1];
        float x2 = pose.keypoints_xy[connection.to * 2];
        float y2 = pose.keypoints_xy[connection.to * 2 + 1];
        
        float score1 = (connection.from < static_cast<int>(pose.keypoint_scores.size())) 
                       ? pose.keypoint_scores[connection.from] : 1.0f;
        float score2 = (connection.to < static_cast<int>(pose.keypoint_scores.size())) 
                       ? pose.keypoint_scores[connection.to] : 1.0f;
        
        if (score1 < 0.5 || score2 < 0.5) {
            continue;
        }
        
        cv::Point pt1(static_cast<int>(x1), static_cast<int>(y1));
        cv::Point pt2(static_cast<int>(x2), static_cast<int>(y2));
        
        draw_line(image, pt1, pt2, connection.color.to_cv_scalar(), 
                  connection.thickness);
    }
}

void PoseRenderer::draw_keypoint(cv::Mat& image, float x, float y, float score, int id)
{
    cv::Point center(static_cast<int>(x), static_cast<int>(y));
    
    cv::Scalar color;
    auto it = keypoint_colors_.find(id);
    if (it != keypoint_colors_.end()) {
        color = it->second.to_cv_scalar();
    } else {
        color = config_.default_color.to_cv_scalar();
    }
    
    draw_circle(image, center, config_.skeleton.keypoint_radius, color, -1);
    
    if (config_.skeleton.show_keypoint_ids) {
        std::string id_text = std::to_string(id);
        draw_text(image, id_text, cv::Point(center.x + 5, center.y - 5),
                  cv::Scalar(255, 255, 255), 0.4, 1, true);
    }
}

void PoseRenderer::set_skeleton_style(const std::string& style)
{
    skeleton_style_ = style;
    
    if (style == "coco") {
        initialize_coco_skeleton();
    } else if (style == "mpi") {
        initialize_mpi_skeleton();
    }
}

void PoseRenderer::initialize_coco_skeleton()
{
    skeleton_connections_.clear();
    keypoint_colors_.clear();
    
    ColorConfig red(255, 0, 0);
    ColorConfig green(0, 255, 0);
    ColorConfig blue(0, 0, 255);
    ColorConfig yellow(255, 255, 0);
    ColorConfig cyan(0, 255, 255);
    ColorConfig magenta(255, 0, 255);
    
    skeleton_connections_.push_back(SkeletonConnection(0, 1, green, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(0, 2, green, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(1, 3, green, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(2, 4, green, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(5, 6, red, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(5, 7, red, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(7, 9, red, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(6, 8, red, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(8, 10, red, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(5, 11, blue, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(6, 12, blue, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(11, 12, blue, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(11, 13, blue, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(13, 15, blue, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(12, 14, blue, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(14, 16, blue, config_.skeleton.line_width));
    
    keypoint_colors_[0] = yellow;
    keypoint_colors_[1] = yellow;
    keypoint_colors_[2] = yellow;
    keypoint_colors_[3] = yellow;
    keypoint_colors_[4] = yellow;
    keypoint_colors_[5] = magenta;
    keypoint_colors_[6] = magenta;
    keypoint_colors_[7] = magenta;
    keypoint_colors_[8] = magenta;
    keypoint_colors_[9] = magenta;
    keypoint_colors_[10] = magenta;
    keypoint_colors_[11] = cyan;
    keypoint_colors_[12] = cyan;
    keypoint_colors_[13] = cyan;
    keypoint_colors_[14] = cyan;
    keypoint_colors_[15] = cyan;
    keypoint_colors_[16] = cyan;
}

void PoseRenderer::initialize_mpi_skeleton()
{
    skeleton_connections_.clear();
    keypoint_colors_.clear();
    
    ColorConfig green(0, 255, 0);
    ColorConfig red(255, 0, 0);
    ColorConfig blue(0, 0, 255);
    
    skeleton_connections_.push_back(SkeletonConnection(0, 1, green, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(1, 2, green, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(2, 3, green, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(3, 4, green, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(1, 5, red, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(5, 6, red, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(6, 7, red, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(1, 8, blue, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(8, 9, blue, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(9, 10, blue, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(10, 11, blue, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(8, 12, blue, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(12, 13, blue, config_.skeleton.line_width));
    skeleton_connections_.push_back(SkeletonConnection(13, 14, blue, config_.skeleton.line_width));
    
    for (int i = 0; i < 15; ++i) {
        keypoint_colors_[i] = ColorConfig(255, 255, 255);
    }
}

}
