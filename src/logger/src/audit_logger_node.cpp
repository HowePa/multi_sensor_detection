#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <diagnostic_msgs/msg/diagnostic_array.hpp>
#include <std_msgs/msg/string.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <sqlite3.h>
#include <string>
#include <memory>
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <filesystem>
#include <sstream>
#include <iomanip>
#include <openssl/sha.h>

using namespace std::chrono_literals;
namespace fs = std::filesystem;

// Struct to hold alert data for asynchronous processing
typedef struct {
    std::string alert_message;
    sensor_msgs::msg::Image::SharedPtr evidence_image;
} AlertData;

class AuditLoggerNode : public rclcpp::Node
{
private:
    // Subscribers
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr alert_subscriber_;
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_subscriber_;
    // Publisher for diagnostic status
    rclcpp::Publisher<diagnostic_msgs::msg::DiagnosticArray>::SharedPtr diagnostic_publisher_;
    // Timer for publishing diagnostic messages
    rclcpp::TimerBase::SharedPtr diagnostic_timer_;
    // Timer for log rotation
    rclcpp::TimerBase::SharedPtr rotation_timer_;
    // SQLite database
    sqlite3* db_;
    // Database parameters
    std::string database_path_;
    std::string evidence_root_path_;
    std::string evidence_image_format_;
    int evidence_image_quality_;
    // Log rotation parameters
    bool enable_auto_rotation_;
    int max_retention_days_;
    int max_storage_size_mb_;
    int rotation_check_interval_s_;
    // Security parameters
    bool enable_hash_check_;
    std::string hash_algorithm_;
    bool read_only_after_write_;
    // Level config
    int min_storage_level_;
    int min_evidence_level_;
    // Latest image (for evidence capture)
    sensor_msgs::msg::Image::SharedPtr latest_image_;
    std::mutex latest_image_mutex_;
    // Alert queue for asynchronous processing
    std::queue<AlertData> alert_queue_;
    std::mutex queue_mutex_;
    std::condition_variable queue_cv_;
    bool processing_;
    std::thread processing_thread_;
    // Status
    bool is_database_connected_;

public:
    AuditLoggerNode() : Node("audit_logger_node"), processing_(true), is_database_connected_(false)
    {
        // Declare parameters
        declare_parameter("storage.type", "sqlite");
        declare_parameter("storage.database_path", "/opt/system/data/audit/audit_log.db");
        declare_parameter("storage.evidence_root_path", "/opt/system/data/audit/evidence/");
        declare_parameter("storage.evidence_image_format", "jpg");
        declare_parameter("storage.evidence_image_quality", 85);
        // Rotation parameters
        declare_parameter("rotation.enable_auto_rotation", true);
        declare_parameter("rotation.max_retention_days", 30);
        declare_parameter("rotation.max_storage_size_mb", 10240);
        declare_parameter("rotation.rotation_check_interval_s", 3600);
        // Security parameters
        declare_parameter("security.enable_hash_check", true);
        declare_parameter("security.hash_algorithm", "sha256");
        declare_parameter("security.read_only_after_write", true);
        // Level config
        declare_parameter("level_config.min_storage_level", 1);
        declare_parameter("level_config.min_evidence_level", 2);

        // Get parameters
        std::string storage_type = get_parameter("storage.type").as_string();
        database_path_ = get_parameter("storage.database_path").as_string();
        evidence_root_path_ = get_parameter("storage.evidence_root_path").as_string();
        evidence_image_format_ = get_parameter("storage.evidence_image_format").as_string();
        evidence_image_quality_ = get_parameter("storage.evidence_image_quality").as_int();
        // Rotation parameters
        enable_auto_rotation_ = get_parameter("rotation.enable_auto_rotation").as_bool();
        max_retention_days_ = get_parameter("rotation.max_retention_days").as_int();
        max_storage_size_mb_ = get_parameter("rotation.max_storage_size_mb").as_int();
        rotation_check_interval_s_ = get_parameter("rotation.rotation_check_interval_s").as_int();
        // Security parameters
        enable_hash_check_ = get_parameter("security.enable_hash_check").as_bool();
        hash_algorithm_ = get_parameter("security.hash_algorithm").as_string();
        read_only_after_write_ = get_parameter("security.read_only_after_write").as_bool();
        // Level config
        min_storage_level_ = get_parameter("level_config.min_storage_level").as_int();
        min_evidence_level_ = get_parameter("level_config.min_evidence_level").as_int();

        // Create directories
        create_directories();

        // Initialize database
        initialize_database();

        // Create subscribers
        alert_subscriber_ = create_subscription<std_msgs::msg::String>(
            "/system/alerts", 10, 
            std::bind(&AuditLoggerNode::alert_callback, this, std::placeholders::_1));

        image_subscriber_ = create_subscription<sensor_msgs::msg::Image>(
            "/sensors/cam_front/image_raw", 10, 
            std::bind(&AuditLoggerNode::image_callback, this, std::placeholders::_1));

        // Create publisher
        diagnostic_publisher_ = create_publisher<diagnostic_msgs::msg::DiagnosticArray>("/system/audit_status", 10);

        // Create timers
        diagnostic_timer_ = create_wall_timer(1s, std::bind(&AuditLoggerNode::publish_diagnostic, this));
        rotation_timer_ = create_wall_timer(std::chrono::seconds(rotation_check_interval_s_), 
                                           std::bind(&AuditLoggerNode::perform_log_rotation, this));

        // Start processing thread
        processing_thread_ = std::thread(&AuditLoggerNode::process_alerts, this);

        RCLCPP_INFO(get_logger(), "Audit logger node initialized");
        RCLCPP_INFO(get_logger(), "Database path: %s", database_path_.c_str());
        RCLCPP_INFO(get_logger(), "Evidence path: %s", evidence_root_path_.c_str());
    }

    ~AuditLoggerNode()
    {
        // Stop processing
        processing_ = false;
        queue_cv_.notify_one();
        if (processing_thread_.joinable()) {
            processing_thread_.join();
        }

        // Close database
        if (db_) {
            sqlite3_close(db_);
        }
    }

    void create_directories()
    {
        // Create evidence directory
        try {
            fs::create_directories(evidence_root_path_);
            RCLCPP_INFO(get_logger(), "Created evidence directory: %s", evidence_root_path_.c_str());
        } catch (const fs::filesystem_error& e) {
            RCLCPP_ERROR(get_logger(), "Failed to create evidence directory: %s", e.what());
        }
    }

    void initialize_database()
    {
        // Create database directory
        fs::path db_path(database_path_);
        try {
            fs::create_directories(db_path.parent_path());
        } catch (const fs::filesystem_error& e) {
            RCLCPP_ERROR(get_logger(), "Failed to create database directory: %s", e.what());
            return;
        }

        // Open database
        int rc = sqlite3_open(database_path_.c_str(), &db_);
        if (rc != SQLITE_OK) {
            RCLCPP_ERROR(get_logger(), "Failed to open database: %s", sqlite3_errmsg(db_));
            return;
        }

        // Create tables
        create_tables();
        is_database_connected_ = true;
        RCLCPP_INFO(get_logger(), "Database initialized successfully");
    }

    void create_tables()
    {
        // Create alert_main table
        const char* create_alert_main = R"(
            CREATE TABLE IF NOT EXISTS alert_main (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                alert_id TEXT NOT NULL UNIQUE,
                timestamp DATETIME NOT NULL,
                alert_level INTEGER NOT NULL,
                source_node TEXT NOT NULL,
                source_sensor_id TEXT NOT NULL,
                category TEXT NOT NULL,
                description TEXT NOT NULL,
                confidence REAL DEFAULT 0,
                has_evidence INTEGER DEFAULT 0,
                evidence_path TEXT DEFAULT NULL,
                data_hash TEXT NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )";

        // Create alert_raw_data table
        const char* create_alert_raw = R"(
            CREATE TABLE IF NOT EXISTS alert_raw_data (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                alert_id TEXT NOT NULL,
                raw_detections TEXT NOT NULL,
                sensor_status TEXT DEFAULT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                FOREIGN KEY (alert_id) REFERENCES alert_main(alert_id)
            )
        )";

        // Create system_operation_log table
        const char* create_system_log = R"(
            CREATE TABLE IF NOT EXISTS system_operation_log (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                timestamp DATETIME NOT NULL,
                operator TEXT NOT NULL,
                operation_type TEXT NOT NULL,
                operation_content TEXT NOT NULL,
                operation_result INTEGER NOT NULL,
                data_hash TEXT NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )";

        // Execute statements
        execute_sql(create_alert_main);
        execute_sql(create_alert_raw);
        execute_sql(create_system_log);
    }

    void execute_sql(const char* sql)
    {
        char* err_msg = nullptr;
        int rc = sqlite3_exec(db_, sql, nullptr, nullptr, &err_msg);
        if (rc != SQLITE_OK) {
            RCLCPP_ERROR(get_logger(), "SQL error: %s", err_msg);
            sqlite3_free(err_msg);
        }
    }

    void alert_callback(const std_msgs::msg::String::SharedPtr alert_msg)
    {
        // Get latest evidence image if needed
        sensor_msgs::msg::Image::SharedPtr evidence_image = nullptr;
        std::lock_guard<std::mutex> lock(latest_image_mutex_);
        if (latest_image_) {
            evidence_image = latest_image_;
        }

        // Add to processing queue
        {   
            std::lock_guard<std::mutex> lock(queue_mutex_);
            AlertData data;
            data.alert_message = alert_msg->data;
            data.evidence_image = evidence_image;
            alert_queue_.push(data);
        }
        queue_cv_.notify_one();
    }

    void image_callback(const sensor_msgs::msg::Image::SharedPtr image_msg)
    {
        // Store latest image for evidence capture
        std::lock_guard<std::mutex> lock(latest_image_mutex_);
        latest_image_ = image_msg;
    }

    void process_alerts()
    {
        while (processing_) {
            AlertData data;
            {
                std::unique_lock<std::mutex> lock(queue_mutex_);
                queue_cv_.wait(lock, [this] { return !alert_queue_.empty() || !processing_; });
                if (!processing_ && alert_queue_.empty()) {
                    break;
                }
                data = alert_queue_.front();
                alert_queue_.pop();
            }

            // Process alert
            process_alert(data);
        }
    }

    void process_alert(const AlertData& data)
    {
        // Generate data hash
        std::string data_hash = generate_hash(data.alert_message);

        // Save evidence image if needed
        std::string evidence_path = "";
        if (data.evidence_image) {
            evidence_path = save_evidence_image(data.alert_message, *data.evidence_image);
        }

        // Insert into database
        insert_alert(data.alert_message, evidence_path, data_hash);

        RCLCPP_INFO(get_logger(), "Processed alert: %s", 
                   data.alert_message.substr(0, 100).c_str());
    }

    std::string generate_hash(const std::string& alert_message)
    {
        // Simple hash generation for demo
        // In a real implementation, this would use SHA256 with chained hash
        std::string input = alert_message;

        unsigned char hash[SHA256_DIGEST_LENGTH];
        SHA256(reinterpret_cast<const unsigned char*>(input.c_str()), input.length(), hash);

        std::stringstream hash_ss;
        for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
            hash_ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
        }

        return hash_ss.str();
    }

    std::string save_evidence_image(const std::string& alert_message, const sensor_msgs::msg::Image& image_msg)
    {
        // Convert sensor_msgs/Image to cv::Mat
        cv_bridge::CvImagePtr cv_ptr;
        try {
            cv_ptr = cv_bridge::toCvCopy(image_msg, sensor_msgs::image_encodings::BGR8);
        } catch (cv_bridge::Exception& e) {
            RCLCPP_ERROR(get_logger(), "cv_bridge exception: %s", e.what());
            return "";
        }

        // Create directory structure
        std::stringstream dir_ss;
        dir_ss << evidence_root_path_ << get_current_date();
        std::string dir_path = dir_ss.str();

        try {
            fs::create_directories(dir_path);
        } catch (const fs::filesystem_error& e) {
            RCLCPP_ERROR(get_logger(), "Failed to create evidence directory: %s", e.what());
            return "";
        }

        // Create filename using timestamp
        auto now = std::chrono::system_clock::now();
        auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
        std::stringstream filename_ss;
        filename_ss << dir_path << "/evidence_" << timestamp << "." << evidence_image_format_;
        std::string file_path = filename_ss.str();

        // Save image
        std::vector<int> params;
        params.push_back(cv::IMWRITE_JPEG_QUALITY);
        params.push_back(evidence_image_quality_);

        if (!cv::imwrite(file_path, cv_ptr->image, params)) {
            RCLCPP_ERROR(get_logger(), "Failed to save evidence image: %s", file_path.c_str());
            return "";
        }

        // Set read-only permission if needed
        if (read_only_after_write_) {
            fs::permissions(file_path, fs::perms::owner_read | fs::perms::group_read | fs::perms::others_read,
                           fs::perm_options::remove);
        }

        return file_path;
    }

    std::string get_current_date()
    {
        auto now = std::chrono::system_clock::now();
        auto time_t_now = std::chrono::system_clock::to_time_t(now);
        std::tm tm_now;
        localtime_r(&time_t_now, &tm_now);

        std::stringstream ss;
        ss << std::put_time(&tm_now, "%Y-%m-%d");
        return ss.str();
    }

    void insert_alert(const std::string& alert_message, const std::string& evidence_path, const std::string& data_hash)
    {
        if (!is_database_connected_) {
            RCLCPP_ERROR(get_logger(), "Database not connected, cannot insert alert");
            return;
        }

        // Get current timestamp
        auto now = std::chrono::system_clock::now();
        auto time_t_stamp = std::chrono::system_clock::to_time_t(now);
        std::tm tm_stamp;
        localtime_r(&time_t_stamp, &tm_stamp);
        std::stringstream timestamp_ss;
        timestamp_ss << std::put_time(&tm_stamp, "%Y-%m-%d %H:%M:%S");
        std::string timestamp_str = timestamp_ss.str();

        // Generate a simple alert ID using timestamp
        std::stringstream alert_id_ss;
        alert_id_ss << "alert_" << std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
        std::string alert_id = alert_id_ss.str();

        // Prepare SQL statement
        const char* sql = R"(
            INSERT INTO alert_main (alert_id, timestamp, alert_level, source_node, source_sensor_id, 
                                   category, description, confidence, has_evidence, evidence_path, data_hash)
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        )";

        sqlite3_stmt* stmt;
        int rc = sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr);
        if (rc != SQLITE_OK) {
            RCLCPP_ERROR(get_logger(), "Failed to prepare SQL statement: %s", sqlite3_errmsg(db_));
            return;
        }

        // Bind parameters
        sqlite3_bind_text(stmt, 1, alert_id.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, timestamp_str.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 3, 1); // Default alert level
        sqlite3_bind_text(stmt, 4, "audit_logger", -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 5, "N/A", -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 6, "GENERAL", -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 7, alert_message.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt, 8, 1.0); // Default confidence
        sqlite3_bind_int(stmt, 9, !evidence_path.empty() ? 1 : 0);
        sqlite3_bind_text(stmt, 10, evidence_path.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 11, data_hash.c_str(), -1, SQLITE_TRANSIENT);

        // Execute statement
        rc = sqlite3_step(stmt);
        if (rc != SQLITE_DONE) {
            RCLCPP_ERROR(get_logger(), "Failed to insert alert: %s", sqlite3_errmsg(db_));
        }

        // Finalize statement
        sqlite3_finalize(stmt);
    }

    void perform_log_rotation()
    {
        if (!enable_auto_rotation_) {
            return;
        }

        RCLCPP_INFO(get_logger(), "Performing log rotation");

        // Delete old logs
        delete_old_logs();

        // Check storage size
        check_storage_size();
    }

    void delete_old_logs()
    {
        // Calculate cutoff date
        auto now = std::chrono::system_clock::now();
        auto cutoff = now - std::chrono::hours(24 * max_retention_days_);
        auto cutoff_time_t = std::chrono::system_clock::to_time_t(cutoff);
        std::tm tm_cutoff;
        localtime_r(&cutoff_time_t, &tm_cutoff);

        std::stringstream cutoff_ss;
        cutoff_ss << std::put_time(&tm_cutoff, "%Y-%m-%d %H:%M:%S");
        std::string cutoff_str = cutoff_ss.str();

        // Delete old alerts from database
        std::stringstream sql_ss;
        sql_ss << R"(
            DELETE FROM alert_raw_data
            WHERE alert_id IN (
                SELECT alert_id FROM alert_main WHERE timestamp < ')
               << cutoff_str << R"('
            )
        )";
        execute_sql(sql_ss.str().c_str());

        sql_ss.str("");
        sql_ss << R"(
            DELETE FROM alert_main
            WHERE timestamp < ')
               << cutoff_str << R"('
        )";
        execute_sql(sql_ss.str().c_str());

        // Delete old evidence files
        delete_old_evidence_files(cutoff);

        RCLCPP_INFO(get_logger(), "Deleted logs older than %s", cutoff_str.c_str());
    }

    void delete_old_evidence_files(const std::chrono::system_clock::time_point& cutoff)
    {
        try {
            for (const auto& entry : fs::recursive_directory_iterator(evidence_root_path_)) {
                if (entry.is_regular_file()) {
                    auto file_time = fs::last_write_time(entry.path());
                    auto file_time_point = std::chrono::system_clock::time_point(
                        std::chrono::duration_cast<std::chrono::system_clock::duration>(
                            file_time.time_since_epoch()));
                    if (file_time_point < cutoff) {
                        fs::remove(entry.path());
                    }
                }
            }
        } catch (const fs::filesystem_error& e) {
            RCLCPP_ERROR(get_logger(), "Error deleting old evidence files: %s", e.what());
        }
    }

    void check_storage_size()
    {
        // Calculate current storage size
        uintmax_t total_size = 0;
        try {
            for (const auto& entry : fs::recursive_directory_iterator(evidence_root_path_)) {
                if (entry.is_regular_file()) {
                    total_size += entry.file_size();
                }
            }
        } catch (const fs::filesystem_error& e) {
            RCLCPP_ERROR(get_logger(), "Error calculating storage size: %s", e.what());
            return;
        }

        // Convert to MB
        double total_size_mb = static_cast<double>(total_size) / (1024 * 1024);
        RCLCPP_INFO(get_logger(), "Current storage usage: %.2f MB", total_size_mb);

        // Check if over limit
        if (total_size_mb > max_storage_size_mb_) {
            RCLCPP_WARN(get_logger(), "Storage usage exceeds limit (%.2f MB > %d MB)", 
                        total_size_mb, max_storage_size_mb_);
            // In a real implementation, we would delete oldest files first
        }
    }

    void publish_diagnostic()
    {
        auto msg = diagnostic_msgs::msg::DiagnosticArray();
        msg.header.stamp = now();

        auto status = diagnostic_msgs::msg::DiagnosticStatus();
        status.name = "audit_logger/status";
        status.level = is_database_connected_ ? diagnostic_msgs::msg::DiagnosticStatus::OK : diagnostic_msgs::msg::DiagnosticStatus::ERROR;
        status.message = is_database_connected_ ? "Audit logger is working normally" : "Database connection failed";

        // Add key-value pairs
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

        msg.status.push_back(status);
        diagnostic_publisher_->publish(msg);
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<AuditLoggerNode>());
    rclcpp::shutdown();
    return 0;
}
