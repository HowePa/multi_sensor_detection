#include "alert/alert_rule_engine_node.hpp"
#include <uuid/uuid.h>
#include <sstream>
#include <algorithm>

namespace alert
{

using namespace std::chrono_literals;

AlertRuleEngineNode::AlertRuleEngineNode(const rclcpp::NodeOptions& options)
: rclcpp::Node("alert_rule_engine_node", options)
, rule_manager_(std::make_unique<RuleManager>())
{
    initialize_parameters();
    load_rules_from_config();
    setup_subscribers();
    setup_publishers();
    setup_services();
    setup_timers();

    RCLCPP_INFO(get_logger(), "Alert rule engine node initialized with %zu rules (%zu enabled)",
                rule_manager_->rule_count(), rule_manager_->enabled_rule_count());
}

void AlertRuleEngineNode::initialize_parameters()
{
    declare_parameter("enable_alert", true);
    declare_parameter("anti_shake_window_ms", 500);
    declare_parameter("suppress_repeat_alert", true);
    declare_parameter("repeat_alert_interval_s", 60);
    declare_parameter("config_file", "");
    declare_parameter("publish_roi_markers", true);

    enable_alert_ = get_parameter("enable_alert").as_bool();
    anti_shake_window_ms_ = get_parameter("anti_shake_window_ms").as_int();
    suppress_repeat_alert_ = get_parameter("suppress_repeat_alert").as_bool();
    repeat_alert_interval_s_ = get_parameter("repeat_alert_interval_s").as_int();
    config_file_path_ = get_parameter("config_file").as_string();
    publish_roi_markers_ = get_parameter("publish_roi_markers").as_bool();
}

void AlertRuleEngineNode::load_rules_from_config()
{
    if (!config_file_path_.empty())
    {
        if (rule_manager_->load_from_yaml(config_file_path_))
        {
            RCLCPP_INFO(get_logger(), "Loaded %zu rules from config file: %s",
                        rule_manager_->rule_count(), config_file_path_.c_str());
            return;
        }
        else
        {
            RCLCPP_WARN(get_logger(), "Failed to load rules from config file: %s, using default rules",
                        config_file_path_.c_str());
        }
    }

    AlertRule rule1;
    rule1.id = "rule_person_intrusion";
    rule1.enabled = true;
    rule1.description = "检测到人员入侵警戒区域";
    rule1.source_task = "primary_object_detection";
    rule1.source_sensor = "cam_front";
    rule1.class_name = "person";
    rule1.min_confidence = 0.7f;
    rule1.roi = ROI(200, 200, 1520, 680);
    rule1.has_roi = true;
    rule1.min_target_count = 1;
    rule1.alert_level = AlertLevel::ERROR;
    rule1.alert_category = "INTRUSION";
    rule1.capture_evidence = true;
    rule1.alert_description = "前端摄像头检测到人员进入警戒区域";
    rule_manager_->add_rule(rule1);

    AlertRule rule2;
    rule2.id = "rule_camera_offline";
    rule2.enabled = true;
    rule2.description = "摄像头设备离线";
    rule2.source_task = "";
    rule2.source_sensor = "";
    rule2.class_name = "";
    rule2.min_confidence = 0.0f;
    rule2.has_roi = false;
    rule2.min_target_count = 0;
    rule2.alert_level = AlertLevel::CRITICAL;
    rule2.alert_category = "DEVICE_FAULT";
    rule2.capture_evidence = false;
    rule2.alert_description = "摄像头设备连接异常，已离线";
    rule_manager_->add_rule(rule2);

    AlertRule rule3;
    rule3.id = "rule_car_detection";
    rule3.enabled = true;
    rule3.description = "检测到车辆";
    rule3.source_task = "primary_object_detection";
    rule3.source_sensor = "cam_front";
    rule3.class_name = "car";
    rule3.min_confidence = 0.8f;
    rule3.has_roi = false;
    rule3.min_target_count = 1;
    rule3.alert_level = AlertLevel::INFO;
    rule3.alert_category = "VEHICLE";
    rule3.capture_evidence = false;
    rule3.alert_description = "前端摄像头检测到车辆";
    rule_manager_->add_rule(rule3);
}

void AlertRuleEngineNode::setup_subscribers()
{
    inference_sub_ = create_subscription<message::msg::InferenceResult>(
        "/perception/primary_object_detection/detections", 10,
        std::bind(&AlertRuleEngineNode::inference_callback, this, std::placeholders::_1));

    diagnostic_sub_ = create_subscription<diagnostic_msgs::msg::DiagnosticArray>(
        "/system/device_status", 10,
        std::bind(&AlertRuleEngineNode::diagnostic_callback, this, std::placeholders::_1));

    sync_status_sub_ = create_subscription<std_msgs::msg::Bool>(
        "/system/sync_status", 10,
        std::bind(&AlertRuleEngineNode::sync_status_callback, this, std::placeholders::_1));
}

void AlertRuleEngineNode::setup_publishers()
{
    alert_pub_ = create_publisher<message::msg::Alert>("/system/alerts", 10);
    alert_array_pub_ = create_publisher<message::msg::AlertArray>("/system/alerts_array", 10);
    
    if (publish_roi_markers_)
    {
        roi_marker_pub_ = create_publisher<visualization_msgs::msg::MarkerArray>(
            "/visualization/alert_rois", 10);
    }
}

void AlertRuleEngineNode::setup_services()
{
    enable_service_ = create_service<std_srvs::srv::SetBool>(
        "~/enable",
        std::bind(&AlertRuleEngineNode::handle_enable_service, this,
                  std::placeholders::_1, std::placeholders::_2));
}

void AlertRuleEngineNode::setup_timers()
{
    if (publish_roi_markers_)
    {
        roi_marker_timer_ = create_wall_timer(
            1s, std::bind(&AlertRuleEngineNode::publish_roi_markers, this));
    }

    cleanup_timer_ = create_wall_timer(
        60s, std::bind(&AlertRuleEngineNode::cleanup_old_alert_times, this));
}

void AlertRuleEngineNode::inference_callback(const message::msg::InferenceResult::SharedPtr msg)
{
    if (!enable_alert_)
    {
        return;
    }

    process_detection_rules(msg);
}

void AlertRuleEngineNode::diagnostic_callback(const diagnostic_msgs::msg::DiagnosticArray::SharedPtr msg)
{
    if (!enable_alert_)
    {
        return;
    }

    for (const auto& status : msg->status)
    {
        if (status.name.find("camera") != std::string::npos &&
            status.level == diagnostic_msgs::msg::DiagnosticStatus::ERROR)
        {
            const AlertRule* rule = rule_manager_->get_rule("rule_camera_offline");
            if (rule && rule->enabled)
            {
                if (!should_suppress_alert(rule->id))
                {
                    record_alert_time(rule->id);
                    AlertContext context;
                    context.rule_id = rule->id;
                    context.target_count = 1;
                    context.max_confidence = 1.0f;
                    context.source_sensor_id = status.name;
                    context.timestamp_ns = msg->header.stamp.nanosec;
                    publish_alert(*rule, context);
                }
            }
        }
    }
}

void AlertRuleEngineNode::sync_status_callback(const std_msgs::msg::Bool::SharedPtr msg)
{
    if (!enable_alert_ || msg->data)
    {
        return;
    }

    AlertRule sync_rule;
    sync_rule.id = "rule_sync_lost";
    sync_rule.enabled = true;
    sync_rule.description = "数据同步丢失";
    sync_rule.alert_level = AlertLevel::WARNING;
    sync_rule.alert_category = "SYSTEM";
    sync_rule.capture_evidence = false;
    sync_rule.alert_description = "多传感器数据同步失败，请检查设备连接";

    if (!should_suppress_alert(sync_rule.id))
    {
        record_alert_time(sync_rule.id);
        AlertContext context;
        context.rule_id = sync_rule.id;
        context.target_count = 1;
        context.max_confidence = 1.0f;
        context.timestamp_ns = this->now().nanoseconds();
        publish_alert(sync_rule, context);
    }
}

void AlertRuleEngineNode::process_detection_rules(const message::msg::InferenceResult::SharedPtr msg)
{
    auto rules = rule_manager_->get_rules_for_task(msg->task_name);
    
    for (AlertRule* rule : rules)
    {
        if (!rule->enabled || rule->source_sensor != msg->source_camera_id)
        {
            continue;
        }
        process_rule(*rule, msg);
    }
}

void AlertRuleEngineNode::process_rule(const AlertRule& rule, const message::msg::InferenceResult::SharedPtr msg)
{
    int target_count = count_matching_targets(rule, msg);

    if (target_count >= rule.min_target_count)
    {
        if (!should_suppress_alert(rule.id))
        {
            record_alert_time(rule.id);
            
            AlertContext context;
            context.rule_id = rule.id;
            context.target_count = target_count;
            context.source_sensor_id = msg->source_camera_id;
            context.source_task = msg->task_name;
            context.timestamp_ns = msg->header.stamp.nanosec;
            
            publish_alert(rule, context);
        }
    }
}

int AlertRuleEngineNode::count_matching_targets(const AlertRule& rule, const message::msg::InferenceResult::SharedPtr msg)
{
    int count = 0;
    float max_conf = 0.0f;

    for (const auto& detection : msg->detections.detections)
    {
        if (detection.results.empty())
        {
            continue;
        }

        const auto& hypothesis = detection.results[0].hypothesis;
        std::string class_name = hypothesis.class_id;
        float confidence = hypothesis.score;

        if (class_name == rule.class_name && confidence >= rule.min_confidence)
        {
            if (rule.has_roi)
            {
                if (check_roi(rule, detection.bbox.center.position.x,
                              detection.bbox.center.position.y,
                              detection.bbox.size_x, detection.bbox.size_y))
                {
                    count++;
                    max_conf = std::max(max_conf, confidence);
                }
            }
            else
            {
                count++;
                max_conf = std::max(max_conf, confidence);
            }
        }
    }

    return count;
}

bool AlertRuleEngineNode::check_roi(const AlertRule& rule, float center_x, float center_y, float size_x, float size_y)
{
    int x = static_cast<int>(center_x - size_x / 2.0f);
    int y = static_cast<int>(center_y - size_y / 2.0f);
    int w = static_cast<int>(size_x);
    int h = static_cast<int>(size_y);

    return rule.roi.contains(x, y, w, h);
}

bool AlertRuleEngineNode::should_suppress_alert(const std::string& rule_id)
{
    if (!suppress_repeat_alert_)
    {
        return false;
    }

    auto it = last_alert_times_.find(rule_id);
    if (it == last_alert_times_.end())
    {
        return false;
    }

    auto now = this->now();
    auto time_since_last = (now - it->second).seconds();

    return time_since_last < repeat_alert_interval_s_;
}

void AlertRuleEngineNode::record_alert_time(const std::string& rule_id)
{
    last_alert_times_[rule_id] = this->now();
}

void AlertRuleEngineNode::publish_alert(const AlertRule& rule, const AlertContext& context)
{
    message::msg::Alert alert_msg = create_alert_message(rule, context);
    alert_pub_->publish(alert_msg);

    RCLCPP_INFO(get_logger(), "Alert: %s (level: %s, count: %d)",
                rule.description.c_str(),
                alert_level_to_string(rule.alert_level).c_str(),
                context.target_count);
}

void AlertRuleEngineNode::publish_roi_markers()
{
    if (!roi_marker_pub_)
    {
        return;
    }

    visualization_msgs::msg::MarkerArray marker_array;
    auto rules = rule_manager_->get_all_rules();

    int id = 0;
    for (const auto& rule : rules)
    {
        if (!rule.has_roi || !rule.enabled)
        {
            continue;
        }

        visualization_msgs::msg::Marker marker;
        marker.header.frame_id = rule.source_sensor;
        marker.header.stamp = this->now();
        marker.ns = "alert_roi";
        marker.id = id++;
        marker.type = visualization_msgs::msg::Marker::LINE_STRIP;
        marker.action = visualization_msgs::msg::Marker::ADD;

        geometry_msgs::msg::Point p1, p2, p3, p4, p5;
        p1.x = rule.roi.x;
        p1.y = rule.roi.y;
        p1.z = 0.0;
        p2.x = rule.roi.x + rule.roi.width;
        p2.y = rule.roi.y;
        p2.z = 0.0;
        p3.x = rule.roi.x + rule.roi.width;
        p3.y = rule.roi.y + rule.roi.height;
        p3.z = 0.0;
        p4.x = rule.roi.x;
        p4.y = rule.roi.y + rule.roi.height;
        p4.z = 0.0;
        p5 = p1;

        marker.points = {p1, p2, p3, p4, p5};

        switch (rule.alert_level)
        {
            case AlertLevel::CRITICAL:
                marker.color.r = 1.0f;
                marker.color.g = 0.0f;
                marker.color.b = 0.0f;
                break;
            case AlertLevel::ERROR:
                marker.color.r = 1.0f;
                marker.color.g = 0.5f;
                marker.color.b = 0.0f;
                break;
            case AlertLevel::WARNING:
                marker.color.r = 1.0f;
                marker.color.g = 1.0f;
                marker.color.b = 0.0f;
                break;
            default:
                marker.color.r = 0.0f;
                marker.color.g = 1.0f;
                marker.color.b = 0.0f;
                break;
        }
        marker.color.a = 0.8f;
        marker.scale.x = 3.0;

        marker_array.markers.push_back(marker);

        visualization_msgs::msg::Marker text_marker;
        text_marker.header = marker.header;
        text_marker.ns = "alert_roi_text";
        text_marker.id = id++;
        text_marker.type = visualization_msgs::msg::Marker::TEXT_VIEW_FACING;
        text_marker.action = visualization_msgs::msg::Marker::ADD;
        text_marker.pose.position.x = rule.roi.x + rule.roi.width / 2.0;
        text_marker.pose.position.y = rule.roi.y - 20.0;
        text_marker.pose.position.z = 0.0;
        text_marker.pose.orientation.w = 1.0;
        text_marker.scale.z = 20.0;
        text_marker.color = marker.color;
        text_marker.text = rule.id + ": " + rule.description;
        marker_array.markers.push_back(text_marker);
    }

    roi_marker_pub_->publish(marker_array);
}

void AlertRuleEngineNode::cleanup_old_alert_times()
{
    auto now = this->now();
    auto it = last_alert_times_.begin();
    while (it != last_alert_times_.end())
    {
        auto time_since_last = (now - it->second).seconds();
        if (time_since_last > repeat_alert_interval_s_ * 2)
        {
            it = last_alert_times_.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

message::msg::Alert AlertRuleEngineNode::create_alert_message(const AlertRule& rule, const AlertContext& context)
{
    message::msg::Alert alert;
    alert.header.stamp = this->now();
    alert.header.frame_id = rule.source_sensor;
    alert.alert_id = generate_uuid();
    alert.level = static_cast<uint8_t>(rule.alert_level);
    alert.source_node = get_name();
    alert.source_sensor_id = context.source_sensor_id;
    alert.category = rule.alert_category;
    alert.description = rule.alert_description;
    alert.confidence = context.max_confidence;
    alert.has_evidence = rule.capture_evidence;
    alert.evidence_path = "";

    return alert;
}

void AlertRuleEngineNode::handle_enable_service(
    const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
    std::shared_ptr<std_srvs::srv::SetBool::Response> response)
{
    enable_alert_ = request->data;
    response->success = true;
    response->message = enable_alert_ ? "Alert engine enabled" : "Alert engine disabled";
    RCLCPP_INFO(get_logger(), "%s", response->message.c_str());
}

std::string AlertRuleEngineNode::generate_uuid() const
{
    uuid_t uuid;
    uuid_generate(uuid);
    char uuid_str[37];
    uuid_unparse(uuid, uuid_str);
    return std::string(uuid_str);
}

}

int main(int argc, char* argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<alert::AlertRuleEngineNode>());
    rclcpp::shutdown();
    return 0;
}
