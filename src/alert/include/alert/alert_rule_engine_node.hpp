#ifndef ALERT__ALERT_RULE_ENGINE_NODE_HPP_
#define ALERT__ALERT_RULE_ENGINE_NODE_HPP_

#include <rclcpp/rclcpp.hpp>
#include <message/msg/inference_result.hpp>
#include <message/msg/alert.hpp>
#include <message/msg/alert_array.hpp>
#include <diagnostic_msgs/msg/diagnostic_array.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_srvs/srv/set_bool.hpp>
#include <visualization_msgs/msg/marker_array.hpp>
#include <chrono>
#include <map>
#include <memory>
#include <string>

#include "alert/alert_types.hpp"
#include "alert/rule_manager.hpp"

namespace alert
{

class AlertRuleEngineNode : public rclcpp::Node
{
public:
    explicit AlertRuleEngineNode(const rclcpp::NodeOptions& options = rclcpp::NodeOptions());
    ~AlertRuleEngineNode() = default;

private:
    void initialize_parameters();

    void load_rules_from_config();

    void setup_subscribers();

    void setup_publishers();

    void setup_services();

    void setup_timers();

    void inference_callback(const message::msg::InferenceResult::SharedPtr msg);

    void diagnostic_callback(const diagnostic_msgs::msg::DiagnosticArray::SharedPtr msg);

    void sync_status_callback(const std_msgs::msg::Bool::SharedPtr msg);

    void process_detection_rules(const message::msg::InferenceResult::SharedPtr msg);

    void process_rule(const AlertRule& rule, const message::msg::InferenceResult::SharedPtr msg);

    int count_matching_targets(const AlertRule& rule, const message::msg::InferenceResult::SharedPtr msg);

    bool check_roi(const AlertRule& rule, float center_x, float center_y, float size_x, float size_y);

    bool should_suppress_alert(const std::string& rule_id);

    void record_alert_time(const std::string& rule_id);

    void publish_alert(const AlertRule& rule, const AlertContext& context);

    void publish_roi_markers();

    void cleanup_old_alert_times();

    message::msg::Alert create_alert_message(const AlertRule& rule, const AlertContext& context);

    void handle_enable_service(
        const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
        std::shared_ptr<std_srvs::srv::SetBool::Response> response);

    rclcpp::Subscription<message::msg::InferenceResult>::SharedPtr inference_sub_;
    rclcpp::Subscription<diagnostic_msgs::msg::DiagnosticArray>::SharedPtr diagnostic_sub_;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr sync_status_sub_;

    rclcpp::Publisher<message::msg::Alert>::SharedPtr alert_pub_;
    rclcpp::Publisher<message::msg::AlertArray>::SharedPtr alert_array_pub_;
    rclcpp::Publisher<visualization_msgs::msg::MarkerArray>::SharedPtr roi_marker_pub_;

    rclcpp::Service<std_srvs::srv::SetBool>::SharedPtr enable_service_;

    rclcpp::TimerBase::SharedPtr roi_marker_timer_;
    rclcpp::TimerBase::SharedPtr cleanup_timer_;

    std::unique_ptr<RuleManager> rule_manager_;

    bool enable_alert_;
    int anti_shake_window_ms_;
    bool suppress_repeat_alert_;
    int repeat_alert_interval_s_;
    std::string config_file_path_;
    bool publish_roi_markers_;

    std::map<std::string, rclcpp::Time> last_alert_times_;

    std::string generate_uuid() const;
};

}

#endif
