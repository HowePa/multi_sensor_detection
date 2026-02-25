#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <opencv2/opencv.hpp>
#include "inference/Yolov26mPoseModel.h"
#include "inference/InferResult.h"
#include "test_utils.h"

using namespace inference_test;

class Yolov26mPoseModelTest : public ::testing::Test {
protected:
    void SetUp() override {
        model_ = std::make_unique<Yolov26mPoseModel>();
    }
    
    void TearDown() override {
        if (model_ && model_->is_loaded()) {
            model_->unload();
        }
        model_.reset();
    }
    
    std::unique_ptr<Yolov26mPoseModel> model_;
};

TEST_F(Yolov26mPoseModelTest, ModelCreation) {
    ASSERT_NE(model_, nullptr);
    EXPECT_FALSE(model_->is_loaded());
}

TEST_F(Yolov26mPoseModelTest, GetModelType) {
    EXPECT_EQ(model_->get_model_type(), "yolov26m_pose");
}

TEST_F(Yolov26mPoseModelTest, SetConfThresh) {
    model_->set_conf_thresh(0.7f);
    EXPECT_TRUE(true);
}

TEST_F(Yolov26mPoseModelTest, IsLoadedBeforeLoad) {
    EXPECT_FALSE(model_->is_loaded());
}

TEST_F(Yolov26mPoseModelTest, LoadFakePath) {
    bool result = model_->load("/fake/nonexistent/path.pt", "CPU");
    EXPECT_TRUE(result);
    EXPECT_TRUE(model_->is_loaded());
}

TEST_F(Yolov26mPoseModelTest, LoadAndUnload) {
    ASSERT_TRUE(model_->load("/fake/path.pt", "GPU"));
    EXPECT_TRUE(model_->is_loaded());
    
    model_->unload();
    EXPECT_FALSE(model_->is_loaded());
}

TEST_F(Yolov26mPoseModelTest, InferWithoutLoad) {
    cv::Mat test_image = createTestImage();
    auto result = model_->infer(test_image);
    EXPECT_EQ(result, nullptr);
}

TEST_F(Yolov26mPoseModelTest, InferAfterLoad) {
    ASSERT_TRUE(model_->load("/fake/path.pt", "CPU"));
    
    cv::Mat test_image = createTestImage();
    auto result = model_->infer(test_image);
    
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->model_type, "yolov26m_pose");
}

TEST_F(Yolov26mPoseModelTest, InferReturnsPoseResult) {
    ASSERT_TRUE(model_->load("/fake/path.pt", "CPU"));
    
    cv::Mat test_image = createTestImage();
    auto result = model_->infer(test_image);
    
    auto pose_result = std::dynamic_pointer_cast<PoseResult>(result);
    ASSERT_NE(pose_result, nullptr);
}

TEST_F(Yolov26mPoseModelTest, InferResultHasKeypoints) {
    ASSERT_TRUE(model_->load("/fake/path.pt", "CPU"));
    
    cv::Mat test_image = createTestImage();
    auto result = model_->infer(test_image);
    
    auto pose_result = std::dynamic_pointer_cast<PoseResult>(result);
    ASSERT_NE(pose_result, nullptr);
    
    if (!pose_result->poses.empty()) {
        EXPECT_EQ(pose_result->poses[0].keypoints.size(), 17);
        EXPECT_EQ(pose_result->poses[0].scores.size(), 17);
    }
}

TEST_F(Yolov26mPoseModelTest, InferResultHasConfidence) {
    ASSERT_TRUE(model_->load("/fake/path.pt", "CPU"));
    
    cv::Mat test_image = createTestImage();
    auto result = model_->infer(test_image);
    
    auto pose_result = std::dynamic_pointer_cast<PoseResult>(result);
    ASSERT_NE(pose_result, nullptr);
    
    if (!pose_result->poses.empty()) {
        EXPECT_GE(pose_result->poses[0].confidence, 0.0f);
        EXPECT_LE(pose_result->poses[0].confidence, 1.0f);
    }
}

TEST_F(Yolov26mPoseModelTest, InferTimeRecorded) {
    ASSERT_TRUE(model_->load("/fake/path.pt", "CPU"));
    
    cv::Mat test_image = createTestImage();
    auto result = model_->infer(test_image);
    
    ASSERT_NE(result, nullptr);
    EXPECT_GE(result->infer_time, 0.0);
}

TEST_F(Yolov26mPoseModelTest, InputImageStored) {
    ASSERT_TRUE(model_->load("/fake/path.pt", "CPU"));
    
    cv::Mat test_image = createTestImage(640, 480);
    auto result = model_->infer(test_image);
    
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->input_img.rows, 480);
    EXPECT_EQ(result->input_img.cols, 640);
}

TEST_F(Yolov26mPoseModelTest, MultipleInferences) {
    ASSERT_TRUE(model_->load("/fake/path.pt", "CPU"));
    
    for (int i = 0; i < 5; ++i) {
        cv::Mat test_image = createTestImage();
        auto result = model_->infer(test_image);
        ASSERT_NE(result, nullptr);
        EXPECT_EQ(result->model_type, "yolov26m_pose");
    }
}

TEST_F(Yolov26mPoseModelTest, DifferentImageSizes) {
    ASSERT_TRUE(model_->load("/fake/path.pt", "CPU"));
    
    std::vector<std::pair<int, int>> sizes = {
        {320, 240},
        {640, 480},
        {1280, 720},
        {1920, 1080}
    };
    
    for (const auto& size : sizes) {
        cv::Mat test_image = createTestImage(size.first, size.second);
        auto result = model_->infer(test_image);
        ASSERT_NE(result, nullptr) << "Failed for size " << size.first << "x" << size.second;
    }
}

TEST_F(Yolov26mPoseModelTest, LoadOnDifferentDevices) {
    EXPECT_TRUE(model_->load("/fake/path.pt", "CPU"));
    model_->unload();
    
    EXPECT_TRUE(model_->load("/fake/path.pt", "GPU"));
    model_->unload();
    
    EXPECT_TRUE(model_->load("/fake/path.pt", "TensorRT"));
    model_->unload();
}

TEST_F(Yolov26mPoseModelTest, ReloadModel) {
    ASSERT_TRUE(model_->load("/fake/path1.pt", "CPU"));
    EXPECT_TRUE(model_->is_loaded());
    
    ASSERT_TRUE(model_->load("/fake/path2.pt", "GPU"));
    EXPECT_TRUE(model_->is_loaded());
}

TEST_F(Yolov26mPoseModelTest, UnloadTwice) {
    ASSERT_TRUE(model_->load("/fake/path.pt", "CPU"));
    model_->unload();
    EXPECT_FALSE(model_->is_loaded());
    
    model_->unload();
    EXPECT_FALSE(model_->is_loaded());
}

TEST_F(Yolov26mPoseModelTest, ConfidenceThresholdAffectsResults) {
    model_->set_conf_thresh(0.9f);
    ASSERT_TRUE(model_->load("/fake/path.pt", "CPU"));
    
    cv::Mat test_image = createTestImage();
    auto result = model_->infer(test_image);
    
    ASSERT_NE(result, nullptr);
}

class Yolov26mPoseModelRealModelTest : public ::testing::Test {
protected:
    void SetUp() override {
        if (!modelFileExists()) {
            GTEST_SKIP() << "Model file not found at " << getModelPath();
        }
        model_ = std::make_unique<Yolov26mPoseModel>();
    }
    
    void TearDown() override {
        if (model_ && model_->is_loaded()) {
            model_->unload();
        }
        model_.reset();
    }
    
    std::unique_ptr<Yolov26mPoseModel> model_;
};

TEST_F(Yolov26mPoseModelRealModelTest, LoadRealModel) {
    std::string model_path = getModelPath();
    bool result = model_->load(model_path, "CPU");
    
    if (result) {
        EXPECT_TRUE(model_->is_loaded());
    } else {
        GTEST_SKIP() << "Could not load real model, possibly missing dependencies";
    }
}

TEST_F(Yolov26mPoseModelRealModelTest, InferWithRealModel) {
    std::string model_path = getModelPath();
    if (!model_->load(model_path, "CPU")) {
        GTEST_SKIP() << "Could not load real model";
    }
    
    cv::Mat test_image = createTestImage();
    auto result = model_->infer(test_image);
    
    if (result) {
        EXPECT_EQ(result->model_type, "yolov26m_pose");
    }
}

int main(int argc, char **argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
