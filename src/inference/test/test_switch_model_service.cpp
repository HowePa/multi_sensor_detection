#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <message/msg/synced_sensor_bundle.hpp>
#include <inference/srv/switch_model.hpp>
#include "inference/InferenceNode.h"
#include "test_utils.h"

using namespace inference_test;

class SwitchModelServiceTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!rclcpp::ok()) {
            rclcpp::init(0, nullptr);
        }
    }
    
    void SetUp() override {
        test_node_ = std::make_shared<rclcpp::Node>("test_switch_model_service");
    }
    
    void TearDown() override {
        inference_node_.reset();
        test_node_.reset();
    }
    
    void createInferenceNode() {
        rclcpp::NodeOptions options;
        options.arguments({
            "--ros-args",
            "-p", "input_topic:=/test/pipeline/synced_bundle",
            "-p", "output_detections_topic:=/test/perception/detections",
            "-p", "model.type:=yolov26m_pose",
            "-p", "model.model_path:=/fake/model.pt",
            "-p", "model.device:=CPU"
        });
        
        inference_node_ = std::make_shared<InferenceNode>();
    }
    
    std::shared_ptr<InferenceNode> inference_node_;
    std::shared_ptr<rclcpp::Node> test_node_;
};

TEST_F(SwitchModelServiceTest, ServiceExists) {
    createInferenceNode();
    
    auto client = test_node_->create_client<inference::srv::SwitchModel>(
        "/inference_node/switch_model");
    
    bool service_ready = client->wait_for_service(std::chrono::milliseconds(2000));
    EXPECT_TRUE(service_ready);
}

TEST_F(SwitchModelServiceTest, SwitchToYolov26mPose) {
    createInferenceNode();
    
    auto client = std::make_shared<SwitchModelClient>(test_node_);
    
    bool call_success = client->call(
        "yolov26m_pose",
        "/fake/yolov26m_pose.pt",
        "CPU"
    );
    
    EXPECT_TRUE(call_success);
    EXPECT_TRUE(client->success());
}

TEST_F(SwitchModelServiceTest, SwitchToInvalidModel) {
    createInferenceNode();
    
    auto client = std::make_shared<SwitchModelClient>(test_node_);
    
    bool call_success = client->call(
        "invalid_model_type",
        "/fake/path.pt",
        "CPU"
    );
    
    EXPECT_TRUE(call_success);
    EXPECT_FALSE(client->success());
    EXPECT_FALSE(client->message().empty());
}

TEST_F(SwitchModelServiceTest, SwitchToYolov11Alias) {
    createInferenceNode();
    
    auto client = std::make_shared<SwitchModelClient>(test_node_);
    
    bool call_success = client->call(
        "yolov11s",
        "/fake/yolov11s.pt",
        "GPU"
    );
    
    EXPECT_TRUE(call_success);
    EXPECT_TRUE(client->success());
}

TEST_F(SwitchModelServiceTest, SwitchToYolov8Det) {
    createInferenceNode();
    
    auto client = std::make_shared<SwitchModelClient>(test_node_);
    
    bool call_success = client->call(
        "yolov8_det",
        "/fake/yolov8.pt",
        "CPU"
    );
    
    EXPECT_TRUE(call_success);
    EXPECT_TRUE(client->success());
}

TEST_F(SwitchModelServiceTest, SwitchMultipleTimes) {
    createInferenceNode();
    
    auto client = std::make_shared<SwitchModelClient>(test_node_);
    
    bool success1 = client->call("yolov26m_pose", "/fake/pose.pt", "CPU");
    EXPECT_TRUE(success1);
    EXPECT_TRUE(client->success());
    
    spinNodes({test_node_, inference_node_}, 500);
    
    bool success2 = client->call("yolov8_det", "/fake/det.pt", "GPU");
    EXPECT_TRUE(success2);
    EXPECT_TRUE(client->success());
    
    spinNodes({test_node_, inference_node_}, 500);
    
    bool success3 = client->call("yolov26m_pose", "/fake/pose2.pt", "CPU");
    EXPECT_TRUE(success3);
    EXPECT_TRUE(client->success());
}

TEST_F(SwitchModelServiceTest, SwitchToDeviceTypes) {
    createInferenceNode();
    
    auto client = std::make_shared<SwitchModelClient>(test_node_);
    
    std::vector<std::string> devices = {"CPU", "GPU", "TensorRT"};
    
    for (const auto& device : devices) {
        bool call_success = client->call("yolov26m_pose", "/fake/model.pt", device);
        EXPECT_TRUE(call_success);
        EXPECT_TRUE(client->success()) << "Failed for device: " << device;
        
        spinNodes({test_node_, inference_node_}, 300);
    }
}

TEST_F(SwitchModelServiceTest, SwitchModelResponseMessage) {
    createInferenceNode();
    
    auto client = std::make_shared<SwitchModelClient>(test_node_);
    
    bool call_success = client->call("yolov26m_pose", "/fake/model.pt", "CPU");
    
    EXPECT_TRUE(call_success);
    EXPECT_TRUE(client->success());
    EXPECT_FALSE(client->message().empty());
}

TEST_F(SwitchModelServiceTest, SwitchModelCaseInsensitive) {
    createInferenceNode();
    
    auto client = std::make_shared<SwitchModelClient>(test_node_);
    
    bool call_success = client->call(
        "YOLOV26M_POSE",
        "/fake/model.pt",
        "CPU"
    );
    
    EXPECT_TRUE(call_success);
    EXPECT_TRUE(client->success());
}

TEST_F(SwitchModelServiceTest, ServiceTimeout) {
    createInferenceNode();
    
    auto client = test_node_->create_client<inference::srv::SwitchModel>(
        "/nonexistent_service");
    
    bool service_ready = client->wait_for_service(std::chrono::milliseconds(100));
    EXPECT_FALSE(service_ready);
}

TEST_F(SwitchModelServiceTest, SwitchAndVerifyInference) {
    createInferenceNode();
    
    auto client = std::make_shared<SwitchModelClient>(test_node_);
    
    bool switch_success = client->call("yolov26m_pose", "/fake/model.pt", "CPU");
    ASSERT_TRUE(switch_success);
    ASSERT_TRUE(client->success());
    
    spinNodes({test_node_, inference_node_}, 500);
    
    auto result_waiter = std::make_shared<InferenceResultWaiter>(
        test_node_, "/test/perception/detections");
    
    auto bundle_pub = test_node_->create_publisher<message::msg::SyncedSensorBundle>(
        "/test/pipeline/synced_bundle", 10);
    
    auto bundle = createTestBundle("cam_front");
    bundle_pub->publish(*bundle);
    
    spinNodes({test_node_, inference_node_}, 2000);
    
    ASSERT_TRUE(result_waiter->wait(3000));
    
    auto result = result_waiter->lastMessage();
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->model_type, "yolov26m_pose");
}

int main(int argc, char **argv) {
    testing::InitGoogleTest(&argc, argv);
    rclcpp::init(argc, argv);
    auto result = RUN_ALL_TESTS();
    rclcpp::shutdown();
    return result;
}
