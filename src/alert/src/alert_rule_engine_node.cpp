#include <rclcpp/rclcpp.hpp>
#include <vision_msgs/msg/detection2_d_array.hpp>
#include <diagnostic_msgs/msg/diagnostic_array.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_msgs/msg/string.hpp>
#include <string>
#include <memory>
#include <vector>
#include <map>
#include <chrono>
#include <random>
#include <sstream>
#include <uuid/uuid.h>

using namespace std::chrono_literals;

// Struct to hold alert rule configuration
typedef struct {
    std::string id;
    bool enabled;
    std::string description;
    std::string source_task;
    std::string source_sensor;
    std::string class_name;
    float min_confidence;
    std::vector<int> in_roi;
    int min_target_count;
    int alert_level;
    std::string alert_category;
    bool capture_evidence;
    std::string alert_description;
} AlertRule;

class AlertRuleEngineNode : public rclcpp::Node
{
private:
    // Subscribers
    rclcpp::Subscription<vision_msgs::msg::Detection2DArray>::SharedPtr detections_subscriber_;
    rclcpp::Subscription<diagnostic_msgs::msg::DiagnosticArray>::SharedPtr diagnostic_subscriber_;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr sync_status_subscriber_;
    // Publisher for alerts
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr alert_publisher_;
    // Parameters
    bool enable_alert_;
    int anti_shake_window_ms_;
    bool suppress_repeat_alert_;
    int repeat_alert_interval_s_;
    // Alert rules
    std::vector<AlertRule> rules_;
    // Last alert times (for repeat suppression)
    std::map<std::string, rclcpp::Time> last_alert_times_;
    // Random number generator for demo
    std::mt19937 rng_;

public:
    AlertRuleEngineNode() : Node("alert_rule_engine_node"), rng_(std::random_device{}())
    {
        // Declare parameters
        declare_parameter("global.enable_alert", true);
        declare_parameter("global.anti_shake_window_ms", 500);
        declare_parameter("global.suppress_repeat_alert", true);
        declare_parameter("global.repeat_alert_interval_s", 60);

        // Get parameters
        enable_alert_ = get_parameter("global.enable_alert").as_bool();
        anti_shake_window_ms_ = get_parameter("global.anti_shake_window_ms").as_int();
        suppress_repeat_alert_ = get_parameter("global.suppress_repeat_alert").as_bool();
        repeat_alert_interval_s_ = get_parameter("global.repeat_alert_interval_s").as_int();

        // Initialize rules (in a real implementation, these would be loaded from config)
        initialize_rules();

        // Create subscribers
        detections_subscriber_ = create_subscription<vision_msgs::msg::Detection2DArray>(
            "/perception/primary_object_detection/detections", 10, 
            std::bind(&AlertRuleEngineNode::detections_callback, this, std::placeholders::_1));

        diagnostic_subscriber_ = create_subscription<diagnostic_msgs::msg::DiagnosticArray>(
            "/system/device_status", 10, 
            std::bind(&AlertRuleEngineNode::diagnostic_callback, this, std::placeholders::_1));

        sync_status_subscriber_ = create_subscription<std_msgs::msg::Bool>(
            "/system/sync_status", 10, 
            std::bind(&AlertRuleEngineNode::sync_status_callback, this, std::placeholders::_1));

        // Create publisher
        alert_publisher_ = create_publisher<std_msgs::msg::String>("/system/alerts", 10);

        RCLCPP_INFO(get_logger(), "Alert rule engine node initialized with %zu rules", rules_.size());
    }

    void initialize_rules()
    {
        // Rule 1: Person intrusion
        AlertRule rule1;
        rule1.id = "rule_person_intrusion";
        rule1.enabled = true;
        rule1.description = "检测到人员入侵警戒区域";
        rule1.source_task = "primary_object_detection";
        rule1.source_sensor = "cam_front";
        rule1.class_name = "person";
        rule1.min_confidence = 0.7;
        rule1.in_roi = {200, 200, 1720, 880};
        rule1.min_target_count = 1;
        rule1.alert_level = 2; // ERROR level
        rule1.alert_category = "INTRUSION";
        rule1.capture_evidence = true;
        rule1.alert_description = "前端摄像头检测到人员进入警戒区域";
        rules_.push_back(rule1);

        // Rule 2: Camera offline
        AlertRule rule2;
        rule2.id = "rule_camera_offline";
        rule2.enabled = true;
        rule2.description = "摄像头设备离线";
        rule2.source_task = "";
        rule2.source_sensor = "";
        rule2.class_name = "";
        rule2.min_confidence = 0.0;
        rule2.in_roi = {};
        rule2.min_target_count = 0;
        rule2.alert_level = 3; // CRITICAL level
        rule2.alert_category = "DEVICE_FAULT";
        rule2.capture_evidence = false;
        rule2.alert_description = "摄像头设备连接异常，已离线";
        rules_.push_back(rule2);

        // Rule 3: Car detection (demo)
        AlertRule rule3;
        rule3.id = "rule_car_detection";
        rule3.enabled = true;
        rule3.description = "检测到车辆";
        rule3.source_task = "primary_object_detection";
        rule3.source_sensor = "cam_front";
        rule3.class_name = "car";
        rule3.min_confidence = 0.8;
        rule3.in_roi = {0, 0, 1920, 1080};
        rule3.min_target_count = 1;
        rule3.alert_level = 0; // INFO level
        rule3.alert_category = "VEHICLE";
        rule3.capture_evidence = false;
        rule3.alert_description = "前端摄像头检测到车辆";
        rules_.push_back(rule3);
    }

    void detections_callback(const vision_msgs::msg::Detection2DArray::SharedPtr detections_msg)
    {
        if (!enable_alert_) {
            return;
        }

        // Process each rule
        for (const auto& rule : rules_) {
            if (!rule.enabled || rule.source_task.empty()) {
                continue;
            }

            // Check if this rule applies to the current task
            if (detections_msg->header.frame_id != rule.source_task) {
                continue;
            }

            // Count targets matching the rule
            int target_count = 0;
            for (const auto& detection : detections_msg->detections) {
                // Check class name
                if (!detection.results.empty()) {
                    std::string class_name = detection.results[0].hypothesis.class_id;
                    float confidence = detection.results[0].hypothesis.score;

                    // Check if class matches and confidence is above threshold
                    if (class_name == rule.class_name && confidence >= rule.min_confidence) {
                        // Check if in ROI
                        if (!rule.in_roi.empty()) {
                            int x = static_cast<int>(detection.bbox.center.position.x - detection.bbox.size_x / 2.0);
                            int y = static_cast<int>(detection.bbox.center.position.y - detection.bbox.size_y / 2.0);
                            int width = static_cast<int>(detection.bbox.size_x);
                            int height = static_cast<int>(detection.bbox.size_y);

                            if (x >= rule.in_roi[0] && y >= rule.in_roi[1] && 
                                x + width <= rule.in_roi[2] && y + height <= rule.in_roi[3]) {
                                target_count++;
                            }
                        } else {
                            target_count++;
                        }
                    }
                }
            }

            // Check if target count meets threshold
            if (target_count >= rule.min_target_count) {
                // Check if we should suppress this alert
                if (suppress_repeat_alert_) {
                    auto now = this->now();
                    auto it = last_alert_times_.find(rule.id);
                    if (it != last_alert_times_.end()) {
                        auto time_since_last = now - it->second;
                        if (time_since_last < std::chrono::seconds(repeat_alert_interval_s_)) {
                            continue; // Suppress repeat alert
                        }
                    }
                    last_alert_times_[rule.id] = now;
                }

                // Generate alert
                generate_alert(rule, target_count);
            }
        }
    }

    void diagnostic_callback(const diagnostic_msgs::msg::DiagnosticArray::SharedPtr diagnostic_msg)
    {
        if (!enable_alert_) {
            return;
        }

        // Check for camera offline
        for (const auto& status : diagnostic_msg->status) {
            if (status.name.find("camera") != std::string::npos && 
                status.level == diagnostic_msgs::msg::DiagnosticStatus::ERROR) {
                // Find the camera offline rule
                for (const auto& rule : rules_) {
                    if (rule.id == "rule_camera_offline" && rule.enabled) {
                        // Check if we should suppress this alert
                        if (suppress_repeat_alert_) {
                            auto now = this->now();
                            auto it = last_alert_times_.find(rule.id);
                            if (it != last_alert_times_.end()) {
                                auto time_since_last = now - it->second;
                                if (time_since_last < std::chrono::seconds(repeat_alert_interval_s_)) {
                                    continue; // Suppress repeat alert
                                }
                            }
                            last_alert_times_[rule.id] = now;
                        }

                        // Generate alert
                        generate_alert(rule, 1);
                    }
                }
            }
        }
    }

    void sync_status_callback(const std_msgs::msg::Bool::SharedPtr status_msg)
    {
        if (!enable_alert_) {
            return;
        }

        // Check if sync is lost
        if (!status_msg->data) {
            // Create a sync lost alert
            AlertRule rule;
            rule.id = "rule_sync_lost";
            rule.enabled = true;
            rule.description = "数据同步丢失";
            rule.source_task = "";
            rule.source_sensor = "";
            rule.class_name = "";
            rule.min_confidence = 0.0;
            rule.in_roi = {};
            rule.min_target_count = 0;
            rule.alert_level = 1; // WARNING level
            rule.alert_category = "SYSTEM";
            rule.capture_evidence = false;
            rule.alert_description = "多传感器数据同步失败，请检查设备连接";

            // Check if we should suppress this alert
            if (suppress_repeat_alert_) {
                auto now = this->now();
                auto it = last_alert_times_.find(rule.id);
                if (it != last_alert_times_.end()) {
                    auto time_since_last = now - it->second;
                    if (time_since_last < std::chrono::seconds(repeat_alert_interval_s_)) {
                        return; // Suppress repeat alert
                    }
                }
                last_alert_times_[rule.id] = now;
            }

            // Generate alert
            generate_alert(rule, 1);
        }
    }

    void generate_alert(const AlertRule& rule, int target_count)
    {
        // Generate unique alert ID
        uuid_t uuid;
        uuid_generate(uuid);
        char uuid_str[37];
        uuid_unparse(uuid, uuid_str);
        std::string alert_id = std::string(uuid_str);

        // Create alert message as string
        std::stringstream alert_ss;
        alert_ss << "[ALERT] " << rule.description << " | Level: " << rule.alert_level 
                 << " | Category: " << rule.alert_category 
                 << " | Count: " << target_count 
                 << " | ID: " << alert_id;

        auto alert_msg = std_msgs::msg::String();
        alert_msg.data = alert_ss.str();

        // Publish alert
        alert_publisher_->publish(alert_msg);
        RCLCPP_INFO(get_logger(), "Generated alert: %s (level: %d, count: %d)", 
                   rule.description.c_str(), rule.alert_level, target_count);
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<AlertRuleEngineNode>());
    rclcpp::shutdown();
    return 0;
}
