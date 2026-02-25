#include <gtest/gtest.h>
#include <opencv2/opencv.hpp>
#include "inference/InferResult.h"

class InferResultTest : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
};

TEST_F(InferResultTest, DetResultCreation) {
    auto result = std::make_shared<DetResult>();
    result->model_type = "yolov8_det";
    result->infer_time = 15.5;
    
    BBox bbox;
    bbox.class_id = 0;
    bbox.class_name = "person";
    bbox.confidence = 0.95f;
    bbox.bbox = cv::Rect(100, 100, 50, 100);
    result->bboxes.push_back(bbox);
    
    EXPECT_EQ(result->model_type, "yolov8_det");
    EXPECT_EQ(result->bboxes.size(), 1);
    EXPECT_FLOAT_EQ(result->bboxes[0].confidence, 0.95f);
    EXPECT_EQ(result->bboxes[0].class_name, "person");
    EXPECT_EQ(result->bboxes[0].class_id, 0);
    EXPECT_EQ(result->bboxes[0].bbox.x, 100);
    EXPECT_EQ(result->bboxes[0].bbox.y, 100);
    EXPECT_EQ(result->bboxes[0].bbox.width, 50);
    EXPECT_EQ(result->bboxes[0].bbox.height, 100);
}

TEST_F(InferResultTest, DetResultMultipleBboxes) {
    auto result = std::make_shared<DetResult>();
    result->model_type = "yolov8_det";
    
    for (int i = 0; i < 5; ++i) {
        BBox bbox;
        bbox.class_id = i;
        bbox.class_name = "class_" + std::to_string(i);
        bbox.confidence = 0.5f + i * 0.1f;
        bbox.bbox = cv::Rect(i * 100, i * 50, 80, 120);
        result->bboxes.push_back(bbox);
    }
    
    EXPECT_EQ(result->bboxes.size(), 5);
    
    for (int i = 0; i < 5; ++i) {
        EXPECT_EQ(result->bboxes[i].class_id, i);
        EXPECT_FLOAT_EQ(result->bboxes[i].confidence, 0.5f + i * 0.1f);
    }
}

TEST_F(InferResultTest, PoseResultCreation) {
    auto result = std::make_shared<PoseResult>();
    result->model_type = "yolov26m_pose";
    result->infer_time = 20.0;
    
    HumanPose pose;
    pose.person_id = 0;
    pose.confidence = 0.92f;
    
    for (int i = 0; i < 17; ++i) {
        pose.keypoints.push_back(cv::Point2f(100.0f + i * 10, 200.0f + i * 5));
        pose.scores.push_back(0.8f + i * 0.01f);
    }
    
    result->poses.push_back(pose);
    
    EXPECT_EQ(result->model_type, "yolov26m_pose");
    EXPECT_EQ(result->poses.size(), 1);
    EXPECT_EQ(result->poses[0].person_id, 0);
    EXPECT_FLOAT_EQ(result->poses[0].confidence, 0.92f);
    EXPECT_EQ(result->poses[0].keypoints.size(), 17);
    EXPECT_EQ(result->poses[0].scores.size(), 17);
}

TEST_F(InferResultTest, PoseResultMultiplePoses) {
    auto result = std::make_shared<PoseResult>();
    result->model_type = "yolov26m_pose";
    
    for (int p = 0; p < 3; ++p) {
        HumanPose pose;
        pose.person_id = p;
        pose.confidence = 0.8f + p * 0.05f;
        
        for (int i = 0; i < 17; ++i) {
            pose.keypoints.push_back(cv::Point2f(100.0f + p * 200 + i * 10, 200.0f + i * 5));
            pose.scores.push_back(0.7f + i * 0.01f);
        }
        
        result->poses.push_back(pose);
    }
    
    EXPECT_EQ(result->poses.size(), 3);
    
    for (int p = 0; p < 3; ++p) {
        EXPECT_EQ(result->poses[p].person_id, p);
        EXPECT_FLOAT_EQ(result->poses[p].confidence, 0.8f + p * 0.05f);
        EXPECT_EQ(result->poses[p].keypoints.size(), 17);
    }
}

TEST_F(InferResultTest, KeypointCoordinatesValid) {
    auto result = std::make_shared<PoseResult>();
    HumanPose pose;
    
    std::vector<std::pair<float, float>> expected_keypoints = {
        {0.0f, 0.0f}, {10.0f, 20.0f}, {30.0f, 40.0f}, {50.0f, 60.0f}
    };
    
    for (const auto& kp : expected_keypoints) {
        pose.keypoints.push_back(cv::Point2f(kp.first, kp.second));
        pose.scores.push_back(0.9f);
    }
    
    result->poses.push_back(pose);
    
    for (size_t i = 0; i < expected_keypoints.size(); ++i) {
        EXPECT_FLOAT_EQ(result->poses[0].keypoints[i].x, expected_keypoints[i].first);
        EXPECT_FLOAT_EQ(result->poses[0].keypoints[i].y, expected_keypoints[i].second);
    }
}

TEST_F(InferResultTest, InferTimeRecorded) {
    auto result = std::make_shared<DetResult>();
    result->infer_time = 25.5;
    
    EXPECT_DOUBLE_EQ(result->infer_time, 25.5);
}

TEST_F(InferResultTest, InputImageStored) {
    auto result = std::make_shared<DetResult>();
    cv::Mat test_image(480, 640, CV_8UC3, cv::Scalar(100, 150, 200));
    result->input_img = test_image.clone();
    
    EXPECT_EQ(result->input_img.rows, 480);
    EXPECT_EQ(result->input_img.cols, 640);
    EXPECT_EQ(result->input_img.channels(), 3);
}

TEST_F(InferResultTest, EmptyResults) {
    auto det_result = std::make_shared<DetResult>();
    det_result->model_type = "yolov8_det";
    
    EXPECT_EQ(det_result->bboxes.size(), 0);
    
    auto pose_result = std::make_shared<PoseResult>();
    pose_result->model_type = "yolov26m_pose";
    
    EXPECT_EQ(pose_result->poses.size(), 0);
}

TEST_F(InferResultTest, BboxRectProperties) {
    BBox bbox;
    bbox.bbox = cv::Rect(50, 100, 200, 300);
    
    EXPECT_EQ(bbox.bbox.x, 50);
    EXPECT_EQ(bbox.bbox.y, 100);
    EXPECT_EQ(bbox.bbox.width, 200);
    EXPECT_EQ(bbox.bbox.height, 300);
    
    int center_x = bbox.bbox.x + bbox.bbox.width / 2;
    int center_y = bbox.bbox.y + bbox.bbox.height / 2;
    
    EXPECT_EQ(center_x, 150);
    EXPECT_EQ(center_y, 250);
}

TEST_F(InferResultTest, HumanPoseKeypointCount) {
    HumanPose pose;
    
    for (int i = 0; i < 17; ++i) {
        pose.keypoints.push_back(cv::Point2f(i * 10.0f, i * 20.0f));
        pose.scores.push_back(0.5f);
    }
    
    EXPECT_EQ(pose.keypoints.size(), 17);
    EXPECT_EQ(pose.scores.size(), 17);
    
    pose.keypoints.clear();
    pose.scores.clear();
    
    EXPECT_EQ(pose.keypoints.size(), 0);
    EXPECT_EQ(pose.scores.size(), 0);
}

int main(int argc, char **argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
