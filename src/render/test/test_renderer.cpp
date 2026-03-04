#include <gtest/gtest.h>
#include "render/render_types.hpp"
#include "render/base_renderer.hpp"
#include "render/detection_renderer.hpp"
#include "render/pose_renderer.hpp"
#include "render/overlay_renderer.hpp"
#include "render/roi_renderer.hpp"
#include "render/renderer_manager.hpp"
#include <opencv2/opencv.hpp>

class RenderTypesTest : public ::testing::Test
{
};

TEST_F(RenderTypesTest, ColorConfigToCvScalar)
{
    render::ColorConfig color(100, 150, 200);
    cv::Scalar scalar = color.to_cv_scalar();
    
    EXPECT_EQ(scalar[0], 200);
    EXPECT_EQ(scalar[1], 150);
    EXPECT_EQ(scalar[2], 100);
}

TEST_F(RenderTypesTest, ColorConfigFromCvScalar)
{
    cv::Scalar scalar(50, 100, 150);
    render::ColorConfig color = render::ColorConfig::from_cv_scalar(scalar);
    
    EXPECT_EQ(color.r, 150);
    EXPECT_EQ(color.g, 100);
    EXPECT_EQ(color.b, 50);
}

TEST_F(RenderTypesTest, RenderConfigDefaults)
{
    render::RenderConfig config;
    
    EXPECT_TRUE(config.bounding_box.enabled);
    EXPECT_EQ(config.bounding_box.line_width, 2);
    EXPECT_TRUE(config.label.enabled);
    EXPECT_TRUE(config.skeleton.enabled);
    EXPECT_TRUE(config.timestamp.enabled);
    EXPECT_TRUE(config.fps.enabled);
}

TEST_F(RenderTypesTest, RenderConfigClassColors)
{
    render::RenderConfig config;
    
    EXPECT_EQ(config.class_colors["person"].r, 0);
    EXPECT_EQ(config.class_colors["person"].g, 255);
    EXPECT_EQ(config.class_colors["person"].b, 0);
    
    EXPECT_EQ(config.class_colors["car"].r, 255);
    EXPECT_EQ(config.class_colors["car"].g, 0);
    EXPECT_EQ(config.class_colors["car"].b, 0);
}

class BaseRendererTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        config_.bounding_box.line_width = 2;
        config_.label.font_scale = 0.6;
    }
    
    render::RenderConfig config_;
};

TEST_F(BaseRendererTest, DetectionRendererInitialize)
{
    render::DetectionRenderer renderer;
    EXPECT_TRUE(renderer.initialize(config_));
    EXPECT_TRUE(renderer.is_enabled());
    EXPECT_EQ(renderer.get_name(), "detection");
    EXPECT_EQ(renderer.get_priority(), 10);
}

TEST_F(BaseRendererTest, PoseRendererInitialize)
{
    render::PoseRenderer renderer;
    EXPECT_TRUE(renderer.initialize(config_));
    EXPECT_TRUE(renderer.is_enabled());
    EXPECT_EQ(renderer.get_name(), "pose");
    EXPECT_EQ(renderer.get_priority(), 20);
}

TEST_F(BaseRendererTest, OverlayRendererInitialize)
{
    render::OverlayRenderer renderer;
    EXPECT_TRUE(renderer.initialize(config_));
    EXPECT_TRUE(renderer.is_enabled());
    EXPECT_EQ(renderer.get_name(), "overlay");
    EXPECT_EQ(renderer.get_priority(), 100);
}

TEST_F(BaseRendererTest, RoiRendererInitialize)
{
    render::RoiRenderer renderer;
    EXPECT_TRUE(renderer.initialize(config_));
    EXPECT_TRUE(renderer.is_enabled());
    EXPECT_EQ(renderer.get_name(), "roi");
    EXPECT_EQ(renderer.get_priority(), 5);
}

TEST_F(BaseRendererTest, EnableDisableRenderer)
{
    render::DetectionRenderer renderer;
    renderer.initialize(config_);
    
    EXPECT_TRUE(renderer.is_enabled());
    
    renderer.set_enabled(false);
    EXPECT_FALSE(renderer.is_enabled());
    
    renderer.set_enabled(true);
    EXPECT_TRUE(renderer.is_enabled());
}

class RendererManagerTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        manager_ = std::make_shared<render::RendererManager>();
        manager_->initialize(config_);
    }
    
    render::RenderConfig config_;
    render::RendererManager::Ptr manager_;
};

TEST_F(RendererManagerTest, Initialize)
{
    EXPECT_EQ(manager_->renderer_count(), 0);
}

TEST_F(RendererManagerTest, RegisterRenderer)
{
    auto renderer = std::make_shared<render::DetectionRenderer>();
    manager_->register_renderer(renderer);
    
    EXPECT_EQ(manager_->renderer_count(), 1);
    EXPECT_NE(manager_->get_renderer("detection"), nullptr);
}

TEST_F(RendererManagerTest, RegisterMultipleRenderers)
{
    manager_->register_renderer(std::make_shared<render::DetectionRenderer>());
    manager_->register_renderer(std::make_shared<render::PoseRenderer>());
    manager_->register_renderer(std::make_shared<render::OverlayRenderer>());
    
    EXPECT_EQ(manager_->renderer_count(), 3);
}

TEST_F(RendererManagerTest, UnregisterRenderer)
{
    manager_->register_renderer(std::make_shared<render::DetectionRenderer>());
    EXPECT_EQ(manager_->renderer_count(), 1);
    
    manager_->unregister_renderer("detection");
    EXPECT_EQ(manager_->renderer_count(), 0);
}

TEST_F(RendererManagerTest, SetRendererEnabled)
{
    manager_->register_renderer(std::make_shared<render::DetectionRenderer>());
    
    manager_->set_renderer_enabled("detection", false);
    EXPECT_FALSE(manager_->is_renderer_enabled("detection"));
    
    manager_->set_renderer_enabled("detection", true);
    EXPECT_TRUE(manager_->is_renderer_enabled("detection"));
}

TEST_F(RendererManagerTest, GetRendererNames)
{
    manager_->register_renderer(std::make_shared<render::DetectionRenderer>());
    manager_->register_renderer(std::make_shared<render::PoseRenderer>());
    
    auto names = manager_->get_renderer_names();
    EXPECT_EQ(names.size(), 2);
}

TEST_F(RendererManagerTest, RendererSortByPriority)
{
    manager_->register_renderer(std::make_shared<render::OverlayRenderer>());
    manager_->register_renderer(std::make_shared<render::DetectionRenderer>());
    manager_->register_renderer(std::make_shared<render::RoiRenderer>());
    
    auto names = manager_->get_renderer_names();
    
    EXPECT_EQ(names[0], "roi");
    EXPECT_EQ(names[1], "detection");
    EXPECT_EQ(names[2], "overlay");
}

class RoiRendererTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        renderer_ = std::make_shared<render::RoiRenderer>();
        renderer_->initialize(config_);
    }
    
    render::RenderConfig config_;
    std::shared_ptr<render::RoiRenderer> renderer_;
};

TEST_F(RoiRendererTest, AddRoi)
{
    renderer_->add_roi("test_roi", cv::Rect(100, 100, 200, 200), cv::Scalar(0, 255, 0), "Test ROI");
    
    EXPECT_TRUE(renderer_->has_roi("test_roi"));
    EXPECT_EQ(renderer_->roi_count(), 1);
}

TEST_F(RoiRendererTest, RemoveRoi)
{
    renderer_->add_roi("test_roi", cv::Rect(100, 100, 200, 200), cv::Scalar(0, 255, 0));
    EXPECT_TRUE(renderer_->has_roi("test_roi"));
    
    renderer_->remove_roi("test_roi");
    EXPECT_FALSE(renderer_->has_roi("test_roi"));
    EXPECT_EQ(renderer_->roi_count(), 0);
}

TEST_F(RoiRendererTest, ClearRois)
{
    renderer_->add_roi("roi1", cv::Rect(0, 0, 100, 100), cv::Scalar(255, 0, 0));
    renderer_->add_roi("roi2", cv::Rect(100, 100, 100, 100), cv::Scalar(0, 255, 0));
    
    EXPECT_EQ(renderer_->roi_count(), 2);
    
    renderer_->clear_rois();
    EXPECT_EQ(renderer_->roi_count(), 0);
}

TEST_F(RoiRendererTest, GetRois)
{
    renderer_->add_roi("roi1", cv::Rect(0, 0, 100, 100), cv::Scalar(255, 0, 0), "ROI 1");
    renderer_->add_roi("roi2", cv::Rect(100, 100, 100, 100), cv::Scalar(0, 255, 0), "ROI 2");
    
    auto rois = renderer_->get_rois();
    EXPECT_EQ(rois.size(), 2);
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
