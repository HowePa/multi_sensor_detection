#ifndef LOGGER__AUDIT_LOGGER_NODE_HPP_
#define LOGGER__AUDIT_LOGGER_NODE_HPP_

#include <rclcpp/rclcpp.hpp>
#include <message/msg/alert.hpp>
#include <message/msg/alert_array.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <diagnostic_msgs/msg/diagnostic_array.hpp>
#include <std_srvs/srv/trigger.hpp>
#include <chrono>
#include <memory>
#include <string>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>

#include "logger/database_manager.hpp"
#include "logger/evidence_manager.hpp"
#include "logger/log_rotator.hpp"

namespace logger
{

struct AlertTask
{
    message::msg::Alert alert;
    sensor_msgs::msg::Image::SharedPtr evidence_image;
};

class AuditLoggerNode : public rclcpp::Node
{
public:
    explicit AuditLoggerNode(const rclcpp::NodeOptions& options = rclcpp::NodeOptions());
    ~AuditLoggerNode();

private:
    void initialize_parameters();
    void initialize_managers();
    void setup_subscribers();
    void setup_publishers();
    void setup_services();
    void setup_timers();

    void alert_callback(const message::msg::Alert::SharedPtr msg);
    void alert_array_callback(const message::msg::AlertArray::SharedPtr msg);
    void image_callback(const sensor_msgs::msg::Image::SharedPtr msg, const std::string& sensor_id);

    void process_alerts_thread();
    void process_alert(const AlertTask& task);

    void publish_diagnostic();
    void perform_rotation();

    AlertRecord alert_to_record(const message::msg::Alert& alert);
    std::string compute_chained_hash(const message::msg::Alert& alert);

    void handle_query_service(
        const std::shared_ptr<std_srvs::srv::Trigger::Request> request,
        std::shared_ptr<std_srvs::srv::Trigger::Response> response);

    void handle_export_service(
        const std::shared_ptr<std_srvs::srv::Trigger::Request> request,
        std::shared_ptr<std_srvs::srv::Trigger::Response> response);

    void handle_cleanup_service(
        const std::shared_ptr<std_srvs::srv::Trigger::Request> request,
        std::shared_ptr<std_srvs::srv::Trigger::Response> response);

    rclcpp::Subscription<message::msg::Alert>::SharedPtr alert_sub_;
    rclcpp::Subscription<message::msg::AlertArray>::SharedPtr alert_array_sub_;
    std::map<std::string, rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr> image_subs_;

    rclcpp::Publisher<diagnostic_msgs::msg::DiagnosticArray>::SharedPtr diagnostic_pub_;

    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr query_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr export_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr cleanup_service_;

    rclcpp::TimerBase::SharedPtr diagnostic_timer_;
    rclcpp::TimerBase::SharedPtr rotation_timer_;

    std::shared_ptr<DatabaseManager> db_manager_;
    std::shared_ptr<EvidenceManager> evidence_manager_;
    std::shared_ptr<LogRotator> log_rotator_;

    std::queue<AlertTask> alert_queue_;
    std::mutex queue_mutex_;
    std::condition_variable queue_cv_;
    bool processing_;
    std::thread processing_thread_;

    std::string database_path_;
    std::string evidence_root_path_;
    std::vector<std::string> image_sources_;
    std::string image_format_;
    int image_quality_;
    bool read_only_after_write_;
    bool enable_hash_check_;

    bool enable_auto_rotation_;
    int max_retention_days_;
    int64_t max_storage_size_mb_;
    int rotation_check_interval_s_;

    int min_storage_level_;
    int min_evidence_level_;

    bool is_initialized_;
};

}

#endif
