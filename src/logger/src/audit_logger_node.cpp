#include "logger/audit_logger_node.hpp"
#include <openssl/sha.h>
#include <uuid/uuid.h>
#include <iomanip>
#include <sstream>

namespace logger
{

using namespace std::chrono_literals;

AuditLoggerNode::AuditLoggerNode(const rclcpp::NodeOptions& options)
: rclcpp::Node("audit_logger_node", options)
, processing_(true)
, is_initialized_(false)
{
    initialize_parameters();
    initialize_managers();
    setup_subscribers();
    setup_publishers();
    setup_services();
    setup_timers();

    processing_thread_ = std::thread(&AuditLoggerNode::process_alerts_thread, this);

    RCLCPP_INFO(get_logger(), "Audit logger node initialized");
    RCLCPP_INFO(get_logger(), "Database: %s", database_path_.c_str());
    RCLCPP_INFO(get_logger(), "Evidence path: %s", evidence_root_path_.c_str());
}

AuditLoggerNode::~AuditLoggerNode()
{
    processing_ = false;
    queue_cv_.notify_one();
    
    if (processing_thread_.joinable()) {
        processing_thread_.join();
    }
}

void AuditLoggerNode::initialize_parameters()
{
    declare_parameter("storage.database_path", "/opt/system/data/audit/audit_log.db");
    declare_parameter("storage.evidence_root_path", "/opt/system/data/audit/evidence/");
    declare_parameter("storage.image_format", "jpg");
    declare_parameter("storage.image_quality", 85);
    declare_parameter("storage.read_only_after_write", true);
    declare_parameter("storage.enable_hash_check", true);
    
    declare_parameter("rotation.enable_auto_rotation", true);
    declare_parameter("rotation.max_retention_days", 30);
    declare_parameter("rotation.max_storage_size_mb", 10240);
    declare_parameter("rotation.rotation_check_interval_s", 3600);
    
    declare_parameter("level_config.min_storage_level", 1);
    declare_parameter("level_config.min_evidence_level", 2);
    
    declare_parameter("image_sources", std::vector<std::string>{"/sensors/cam_front/image_raw"});

    database_path_ = get_parameter("storage.database_path").as_string();
    evidence_root_path_ = get_parameter("storage.evidence_root_path").as_string();
    image_format_ = get_parameter("storage.image_format").as_string();
    image_quality_ = get_parameter("storage.image_quality").as_int();
    read_only_after_write_ = get_parameter("storage.read_only_after_write").as_bool();
    enable_hash_check_ = get_parameter("storage.enable_hash_check").as_bool();
    
    enable_auto_rotation_ = get_parameter("rotation.enable_auto_rotation").as_bool();
    max_retention_days_ = get_parameter("rotation.max_retention_days").as_int();
    max_storage_size_mb_ = get_parameter("rotation.max_storage_size_mb").as_int();
    rotation_check_interval_s_ = get_parameter("rotation.rotation_check_interval_s").as_int();
    
    min_storage_level_ = get_parameter("level_config.min_storage_level").as_int();
    min_evidence_level_ = get_parameter("level_config.min_evidence_level").as_int();
    
    image_sources_ = get_parameter("image_sources").as_string_array();
}

void AuditLoggerNode::initialize_managers()
{
    db_manager_ = std::make_shared<DatabaseManager>();
    if (!db_manager_->initialize(database_path_)) {
        RCLCPP_ERROR(get_logger(), "Failed to initialize database manager");
        return;
    }

    EvidenceConfig evidence_config;
    evidence_config.evidence_root_path = evidence_root_path_;
    evidence_config.image_format = image_format_;
    evidence_config.image_quality = image_quality_;
    evidence_config.read_only_after_write = read_only_after_write_;
    evidence_config.enable_hash_check = enable_hash_check_;
    
    evidence_manager_ = std::make_shared<EvidenceManager>();
    evidence_manager_->initialize(evidence_config);

    RotationConfig rotation_config;
    rotation_config.enable_auto_rotation = enable_auto_rotation_;
    rotation_config.max_retention_days = max_retention_days_;
    rotation_config.max_storage_size_mb = max_storage_size_mb_;
    rotation_config.rotation_check_interval_s = rotation_check_interval_s_;
    rotation_config.storage_warning_threshold = 0.9;
    
    log_rotator_ = std::make_shared<LogRotator>();
    log_rotator_->initialize(rotation_config, db_manager_, evidence_manager_);
    
    log_rotator_->set_rotation_callback([this](const RotationStats& stats) {
        RCLCPP_INFO(get_logger(), "Log rotation completed: %d alerts deleted, %ld evidence files deleted",
                    stats.alerts_deleted, stats.evidence_files_deleted);
    });

    is_initialized_ = true;
}

void AuditLoggerNode::setup_subscribers()
{
    alert_sub_ = create_subscription<message::msg::Alert>(
        "/system/alerts", 10,
        std::bind(&AuditLoggerNode::alert_callback, this, std::placeholders::_1));

    alert_array_sub_ = create_subscription<message::msg::AlertArray>(
        "/system/alerts_array", 10,
        std::bind(&AuditLoggerNode::alert_array_callback, this, std::placeholders::_1));

    for (const auto& source : image_sources_) {
        std::string sensor_id = source;
        size_t pos = source.find("/image_raw");
        if (pos != std::string::npos) {
            sensor_id = source.substr(0, pos);
            pos = sensor_id.rfind('/');
            if (pos != std::string::npos) {
                sensor_id = sensor_id.substr(pos + 1);
            }
        }
        
        image_subs_[sensor_id] = create_subscription<sensor_msgs::msg::Image>(
            source, 10,
            [this, sensor_id](const sensor_msgs::msg::Image::SharedPtr msg) {
                image_callback(msg, sensor_id);
            });
        
        RCLCPP_INFO(get_logger(), "Subscribed to image source: %s (sensor_id: %s)", 
                    source.c_str(), sensor_id.c_str());
    }
}

void AuditLoggerNode::setup_publishers()
{
    diagnostic_pub_ = create_publisher<diagnostic_msgs::msg::DiagnosticArray>(
        "/system/audit_status", 10);
}

void AuditLoggerNode::setup_services()
{
    query_service_ = create_service<std_srvs::srv::Trigger>(
        "~/query_stats",
        std::bind(&AuditLoggerNode::handle_query_service, this,
                  std::placeholders::_1, std::placeholders::_2));
    
    export_service_ = create_service<std_srvs::srv::Trigger>(
        "~/export_data",
        std::bind(&AuditLoggerNode::handle_export_service, this,
                  std::placeholders::_1, std::placeholders::_2));
    
    cleanup_service_ = create_service<std_srvs::srv::Trigger>(
        "~/force_cleanup",
        std::bind(&AuditLoggerNode::handle_cleanup_service, this,
                  std::placeholders::_1, std::placeholders::_2));
}

void AuditLoggerNode::setup_timers()
{
    diagnostic_timer_ = create_wall_timer(1s, 
        std::bind(&AuditLoggerNode::publish_diagnostic, this));
    
    rotation_timer_ = create_wall_timer(
        std::chrono::seconds(rotation_check_interval_s_),
        std::bind(&AuditLoggerNode::perform_rotation, this));
}

void AuditLoggerNode::alert_callback(const message::msg::Alert::SharedPtr msg)
{
    AlertTask task;
    task.alert = *msg;
    
    if (msg->level >= min_evidence_level_ && !msg->source_sensor_id.empty()) {
        task.evidence_image = evidence_manager_->get_cached_image(msg->source_sensor_id);
    }
    
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        alert_queue_.push(task);
    }
    queue_cv_.notify_one();
}

void AuditLoggerNode::alert_array_callback(const message::msg::AlertArray::SharedPtr msg)
{
    for (const auto& alert : msg->alerts) {
        AlertTask task;
        task.alert = alert;
        
        if (alert.level >= min_evidence_level_ && !alert.source_sensor_id.empty()) {
            task.evidence_image = evidence_manager_->get_cached_image(alert.source_sensor_id);
        }
        
        {
            std::lock_guard<std::mutex> lock(queue_mutex_);
            alert_queue_.push(task);
        }
    }
    queue_cv_.notify_one();
}

void AuditLoggerNode::image_callback(const sensor_msgs::msg::Image::SharedPtr msg, const std::string& sensor_id)
{
    evidence_manager_->cache_image(sensor_id, msg);
}

void AuditLoggerNode::process_alerts_thread()
{
    while (processing_) {
        AlertTask task;
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            queue_cv_.wait(lock, [this] { return !alert_queue_.empty() || !processing_; });
            
            if (!processing_ && alert_queue_.empty()) {
                break;
            }
            
            if (alert_queue_.empty()) {
                continue;
            }
            
            task = alert_queue_.front();
            alert_queue_.pop();
        }
        
        process_alert(task);
    }
}

void AuditLoggerNode::process_alert(const AlertTask& task)
{
    if (!is_initialized_) {
        return;
    }

    if (task.alert.level < min_storage_level_) {
        return;
    }

    AlertRecord record = alert_to_record(task.alert);
    record.data_hash = compute_chained_hash(task.alert);

    if (task.alert.has_evidence && task.evidence_image) {
        std::string evidence_path = evidence_manager_->save_evidence_image(
            task.alert.alert_id, *task.evidence_image);
        if (!evidence_path.empty()) {
            record.has_evidence = true;
            record.evidence_path = evidence_path;
        }
    }

    if (db_manager_->insert_alert(record)) {
        RCLCPP_DEBUG(get_logger(), "Stored alert: %s", task.alert.alert_id.c_str());
    } else {
        RCLCPP_ERROR(get_logger(), "Failed to store alert: %s", task.alert.alert_id.c_str());
    }
}

void AuditLoggerNode::publish_diagnostic()
{
    auto msg = diagnostic_msgs::msg::DiagnosticArray();
    msg.header.stamp = now();

    auto status = diagnostic_msgs::msg::DiagnosticStatus();
    status.name = "audit_logger/status";
    
    if (is_initialized_ && db_manager_->is_connected()) {
        status.level = diagnostic_msgs::msg::DiagnosticStatus::OK;
        status.message = "Audit logger is working normally";
    } else {
        status.level = diagnostic_msgs::msg::DiagnosticStatus::ERROR;
        status.message = "Audit logger initialization failed";
    }

    status.values.push_back(diagnostic_msgs::msg::KeyValue());
    status.values.back().key = "database_path";
    status.values.back().value = database_path_;

    status.values.push_back(diagnostic_msgs::msg::KeyValue());
    status.values.back().key = "evidence_path";
    status.values.back().value = evidence_root_path_;

    status.values.push_back(diagnostic_msgs::msg::KeyValue());
    status.values.back().key = "queue_size";
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        status.values.back().value = std::to_string(alert_queue_.size());
    }

    status.values.push_back(diagnostic_msgs::msg::KeyValue());
    status.values.back().key = "database_size_mb";
    status.values.back().value = std::to_string(
        static_cast<double>(db_manager_->get_database_size()) / (1024.0 * 1024.0));

    status.values.push_back(diagnostic_msgs::msg::KeyValue());
    status.values.back().key = "evidence_size_mb";
    status.values.back().value = std::to_string(
        static_cast<double>(evidence_manager_->get_total_evidence_size()) / (1024.0 * 1024.0));

    msg.status.push_back(status);
    diagnostic_pub_->publish(msg);
}

void AuditLoggerNode::perform_rotation()
{
    if (!is_initialized_) {
        return;
    }

    RCLCPP_INFO(get_logger(), "Performing log rotation...");
    RotationStats stats = log_rotator_->perform_rotation();
    
    RCLCPP_INFO(get_logger(), "Rotation complete: %d alerts deleted, %ld evidence files deleted, %.2f MB total",
                stats.alerts_deleted, stats.evidence_files_deleted, stats.current_storage_size_mb);
}

AlertRecord AuditLoggerNode::alert_to_record(const message::msg::Alert& alert)
{
    AlertRecord record;
    record.alert_id = alert.alert_id;
    record.timestamp = std::chrono::system_clock::from_time_t(
        static_cast<time_t>(alert.header.stamp.sec) + 
        static_cast<time_t>(alert.header.stamp.nanosec) / 1000000000);
    record.alert_level = alert.level;
    record.source_node = alert.source_node;
    record.source_sensor_id = alert.source_sensor_id;
    record.category = alert.category;
    record.description = alert.description;
    record.confidence = alert.confidence;
    record.has_evidence = alert.has_evidence;
    record.evidence_path = alert.evidence_path;
    
    return record;
}

std::string AuditLoggerNode::compute_chained_hash(const message::msg::Alert& alert)
{
    std::string prev_hash = db_manager_->get_last_hash();
    
    std::stringstream ss;
    ss << alert.alert_id 
       << std::to_string(alert.level)
       << alert.category
       << alert.description
       << std::to_string(alert.confidence)
       << prev_hash;
    
    std::string input = ss.str();
    
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(input.c_str()), 
           input.length(), hash);
    
    std::stringstream hash_ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        hash_ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    
    return hash_ss.str();
}

void AuditLoggerNode::handle_query_service(
    const std::shared_ptr<std_srvs::srv::Trigger::Request>,
    std::shared_ptr<std_srvs::srv::Trigger::Response> response)
{
    auto now = std::chrono::system_clock::now();
    auto start = now - std::chrono::hours(24);
    
    auto stats = db_manager_->get_statistics(start, now);
    
    std::stringstream ss;
    ss << "Statistics (last 24h): Total=" << stats.total_count;
    ss << ", INFO=" << stats.count_by_level[0];
    ss << ", WARNING=" << stats.count_by_level[1];
    ss << ", ERROR=" << stats.count_by_level[2];
    ss << ", CRITICAL=" << stats.count_by_level[3];
    
    response->success = true;
    response->message = ss.str();
}

void AuditLoggerNode::handle_export_service(
    const std::shared_ptr<std_srvs::srv::Trigger::Request>,
    std::shared_ptr<std_srvs::srv::Trigger::Response> response)
{
    response->success = false;
    response->message = "Export functionality not yet implemented";
}

void AuditLoggerNode::handle_cleanup_service(
    const std::shared_ptr<std_srvs::srv::Trigger::Request>,
    std::shared_ptr<std_srvs::srv::Trigger::Response> response)
{
    if (!is_initialized_) {
        response->success = false;
        response->message = "Logger not initialized";
        return;
    }

    RotationStats stats = log_rotator_->perform_full_rotation();
    
    response->success = true;
    std::stringstream ss;
    ss << "Cleanup complete: " << stats.alerts_deleted << " alerts, " 
       << stats.evidence_files_deleted << " evidence files deleted";
    response->message = ss.str();
}

}

int main(int argc, char* argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<logger::AuditLoggerNode>());
    rclcpp::shutdown();
    return 0;
}
