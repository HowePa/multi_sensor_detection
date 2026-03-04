#ifndef RENDER__POSE_RENDERER_HPP_
#define RENDER__POSE_RENDERER_HPP_

#include "render/base_renderer.hpp"
#include <message/msg/pose2_d.hpp>
#include <vector>

namespace render
{

struct SkeletonConnection
{
    int from;
    int to;
    ColorConfig color;
    int thickness;
    
    SkeletonConnection(int f, int t, const ColorConfig& c, int th = 2)
        : from(f), to(t), color(c), thickness(th) {}
};

class PoseRenderer : public BaseRenderer
{
public:
    PoseRenderer();
    ~PoseRenderer() override = default;
    
    bool initialize(const RenderConfig& config) override;
    void render(RenderContext& context) override;
    int get_priority() const override { return 20; }
    
    void set_skeleton_style(const std::string& style);

private:
    void draw_keypoints(cv::Mat& image,
                        const std::vector<message::msg::Pose2D>& poses);
    
    void draw_skeleton(cv::Mat& image,
                       const message::msg::Pose2D& pose);
    
    void draw_keypoint(cv::Mat& image,
                       float x, float y, float score, int id);
    
    void initialize_coco_skeleton();
    void initialize_mpi_skeleton();
    
    std::vector<SkeletonConnection> skeleton_connections_;
    std::map<int, ColorConfig> keypoint_colors_;
    std::string skeleton_style_;
};

}

#endif
