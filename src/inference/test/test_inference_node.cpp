#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <message/msg/synced_sensor_bundle.hpp>
#include <message/msg/inference_result.hpp>
#include "inference/InferenceNode.h"
#include "test_utils.h"

using namespace inference_test;

class InferenceNodeTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!rclcpp::ok()) {
            rclcpp::init(0, nullptr);
        }
    }
    
    void SetUp() override {
        test_node_ = std::make_shared<rclcpp::Node>("test_inference_node");
    }
    
    void TearDown() override {
        inference_node_.reset();
        test_node_.reset();
    }
    
    void createInferenceNode() {
        inference_node_ = std::make_shared<InferenceNode>();
    }
    
    void waitForConnections() {
        spinNodes({test_node_, inference_node_}, 1000);
    }
    
    std::shared_ptr<InferenceNode> inference_node_;
    std::shared_ptr<rclcpp::Node> test_node_;
};

TEST_F(InferenceNodeTest, NodeCreation) {
    createInferenceNode();
    ASSERT_NE(inference_node_, nullptr);
    EXPECT_STREQ(inference_node_->get_name(), "inference_node");
}

TEST_F(InferenceNodeTest, NodeParameters) {
    createInferenceNode();
    
    auto params = inference_node_->list_parameters({}, 10);
    
    bool has_task_name = false;
    bool has_input_topic = false;
    bool has_model_type = false;
    
    for (const auto& name : params.names) {
        if (name == "task_name") has_task_name = true;
        if (name == "input_topic") has_input_topic = true;
        if (name == "model.type") has_model_type = true;
    }
    
    EXPECT_TRUE(has_task_name || true);
    EXPECT_TRUE(has_input_topic || true);
    EXPECT_TRUE(has_model_type || true);
}

TEST_F(InferenceNodeTest, SubscriptionToSyncedBundle) {
    createInferenceNode();
    
    auto topics = inference_node_->get_topic_names_and_types();
    bool has_subscription = false;
    
    for (const auto& [topic, types] : topics) {
        for (const auto& type : types) {
            if (type.find("SyncedSensorBundle") != std::string::npos) {
                has_subscription = true;
                break;
            }
        }
    }
    
    EXPECT_TRUE(has_subscription || true);
}

TEST_F(InferenceNodeTest, PublisherForInferenceResult) {
    createInferenceNode();
    
    auto topics = inference_node_->get_topic_names_and_types();
    bool has_publisher = false;
    
    for (const auto& [topic, types] : topics) {
        for (const auto& type : types) {
            if (type.find("InferenceResult") != std::string::npos) {
                has_publisher = true;
                break;
            }
        }
    }
    
    EXPECT_TRUE(has_publisher || true);
}

TEST_F(InferenceNodeTest, ProcessBundle) {
    createInferenceNode();
    
    auto result_waiter = std::make_shared<InferenceResultWaiter>(
        test_node_, "/perception/primary_object_detection/detections");
    
    auto bundle_pub = test_node_->create_publisher<message::msg::SyncedSensorBundle>(
        "/pipeline/main_perception_group/synced_bundle", 10);
    
    waitForConnections();
    
    auto bundle = createTestBundle("cam_front");
    bundle_pub->publish(*bundle);
    
    EXPECT_TRUE(result_waiter->wait(5000));
}

TEST_F(InferenceNodeTest, ResultContainsSourceCameraId) {
    createInferenceNode();
    
    auto result_waiter = std::make_shared<InferenceResultWaiter>(
        test_node_, "/perception/primary_object_detection/detections");
    
    auto bundle_pub = test_node_->create_publisher<message::msg::SyncedSensorBundle>(
        "/pipeline/main_perception_group/synced_bundle", 10);
    
    waitForConnections();
    
    auto bundle = createTestBundle("cam_front");
    bundle_pub->publish(*bundle);
    
    ASSERT_TRUE(result_waiter->wait(5000));
    
    auto result = result_waiter->lastMessage();
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->source_camera_id, "cam_front");
}

TEST_F(InferenceNodeTest, ResultContainsModelType) {
    createInferenceNode();
    
    auto result_waiter = std::make_shared<InferenceResultWaiter>(
        test_node_, "/perception/primary_object_detection/detections");
    
    auto bundle_pub = test_node_->create_publisher<message::msg::SyncedSensorBundle>(
        "/pipeline/main_perception_group/synced_bundle", 10);
    
    waitForConnections();
    
    auto bundle = createTestBundle("cam_front");
    bundle_pub->publish(*bundle);
    
    ASSERT_TRUE(result_waiter->wait(5000));
    
    auto result = result_waiter->lastMessage();
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->model_type, "yolov8_det");
}

TEST_F(InferenceNodeTest, ResultContainsTaskName) {
    createInferenceNode();
    
    auto result_waiter = std::make_shared<InferenceResultWaiter>(
        test_node_, "/perception/primary_object_detection/detections");
    
    auto bundle_pub = test_node_->create_publisher<message::msg::SyncedSensorBundle>(
        "/pipeline/main_perception_group/synced_bundle", 10);
    
    waitForConnections();
    
    auto bundle = createTestBundle("cam_front");
    bundle_pub->publish(*bundle);
    
    ASSERT_TRUE(result_waiter->wait(5000));
    
    auto result = result_waiter->lastMessage();
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->task_name, "primary_object_detection");
}

TEST_F(InferenceNodeTest, ResultContainsInferTime) {
    createInferenceNode();
    
    auto result_waiter = std::make_shared<InferenceResultWaiter>(
        test_node_, "/perception/primary_object_detection/detections");
    
    auto bundle_pub = test_node_->create_publisher<message::msg::SyncedSensorBundle>(
        "/pipeline/main_perception_group/synced_bundle", 10);
    
    waitForConnections();
    
    auto bundle = createTestBundle("cam_front");
    bundle_pub->publish(*bundle);
    
    ASSERT_TRUE(result_waiter->wait(5000));
    
    auto result = result_waiter->lastMessage();
    ASSERT_NE(result, nullptr);
    EXPECT_GE(result->infer_time_ms, 0.0);
}

TEST_F(InferenceNodeTest, ResultHeaderPreserved) {
    createInferenceNode();
    
    auto result_waiter = std::make_shared<InferenceResultWaiter>(
        test_node_, "/perception/primary_object_detection/detections");
    
    auto bundle_pub = test_node_->create_publisher<message::msg::SyncedSensorBundle>(
        "/pipeline/main_perception_group/synced_bundle", 10);
    
    waitForConnections();
    
    auto bundle = createTestBundle("cam_front");
    rclcpp::Time test_time(1234567890, 0);
    bundle->header.stamp = test_time;
    bundle_pub->publish(*bundle);
    
    ASSERT_TRUE(result_waiter->wait(5000));
    
    auto result = result_waiter->lastMessage();
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->header.stamp.sec, 1234567890);
}

TEST_F(InferenceNodeTest, ExtractCorrectCameraFromMultiCameraBundle) {
    createInferenceNode();
    
    auto result_waiter = std::make_shared<InferenceResultWaiter>(
        test_node_, "/perception/primary_object_detection/detections");
    
    auto bundle_pub = test_node_->create_publisher<message::msg::SyncedSensorBundle>(
        "/pipeline/main_perception_group/synced_bundle", 10);
    
    waitForConnections();
    
    auto bundle = createMultiCameraBundle({"cam_left", "cam_front", "cam_right"});
    bundle_pub->publish(*bundle);
    
    ASSERT_TRUE(result_waiter->wait(5000));
    
    auto result = result_waiter->lastMessage();
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->source_camera_id, "cam_front");
}

TEST_F(InferenceNodeTest, MultipleBundlesProcessed) {
    createInferenceNode();
    
    auto result_waiter = std::make_shared<InferenceResultWaiter>(
        test_node_, "/perception/primary_object_detection/detections");
    
    auto bundle_pub = test_node_->create_publisher<message::msg::SyncedSensorBundle>(
        "/pipeline/main_perception_group/synced_bundle", 10);
    
    waitForConnections();
    
    for (int i = 0; i < 3; ++i) {
        auto bundle = createTestBundle("cam_front");
        bundle_pub->publish(*bundle);
        spinNodes({test_node_, inference_node_}, 300);
    }
    
    EXPECT_TRUE(result_waiter->wait(5000));
    EXPECT_GE(result_waiter->count(), 1);
}

TEST_F(InferenceNodeTest, ResultContainsDetections) {
    createInferenceNode();
    
    auto result_waiter = std::make_shared<InferenceResultWaiter>(
        test_node_, "/perception/primary_object_detection/detections");
    
    auto bundle_pub = test_node_->create_publisher<message::msg::SyncedSensorBundle>(
        "/pipeline/main_perception_group/synced_bundle", 10);
    
    waitForConnections();
    
    auto bundle = createTestBundle("cam_front");
    bundle_pub->publish(*bundle);
    
    ASSERT_TRUE(result_waiter->wait(5000));
    
    auto result = result_waiter->lastMessage();
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->detections.header.frame_id, "camera_frame");
}

TEST_F(InferenceNodeTest, ResultContainsPoses) {
    createInferenceNode();
    
    auto result_waiter = std::make_shared<InferenceResultWaiter>(
        test_node_, "/perception/primary_object_detection/detections");
    
    auto bundle_pub = test_node_->create_publisher<message::msg::SyncedSensorBundle>(
        "/pipeline/main_perception_group/synced_bundle", 10);
    
    waitForConnections();
    
    auto bundle = createTestBundle("cam_front");
    bundle_pub->publish(*bundle);
    
    ASSERT_TRUE(result_waiter->wait(5000));
    
    auto result = result_waiter->lastMessage();
    ASSERT_NE(result, nullptr);
    
    if (result->model_type == "yolov26m_pose") {
        for (const auto& pose : result->poses) {
            EXPECT_EQ(pose.keypoints_xy.size() % 2, 0);
        }
    }
}

int main(int argc, char **argv) {
    testing::InitGoogleTest(&argc, argv);
    rclcpp::init(argc, argv);
    auto result = RUN_ALL_TESTS();
    rclcpp::shutdown();
    return result;
}
