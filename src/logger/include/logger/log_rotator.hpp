#ifndef LOGGER__LOG_ROTATOR_HPP_
#define LOGGER__LOG_ROTATOR_HPP_

#include <string>
#include <memory>
#include <functional>
#include <chrono>
#include <mutex>

namespace logger
{

class DatabaseManager;
class EvidenceManager;

struct RotationConfig
{
    bool enable_auto_rotation;
    int max_retention_days;
    int64_t max_storage_size_mb;
    int rotation_check_interval_s;
    double storage_warning_threshold;
};

struct RotationStats
{
    int alerts_deleted;
    int64_t evidence_files_deleted;
    int64_t bytes_freed;
    std::chrono::system_clock::time_point last_rotation_time;
    double current_storage_size_mb;
};

class LogRotator
{
public:
    using RotationCallback = std::function<void(const RotationStats&)>;

    LogRotator();
    ~LogRotator() = default;

    void initialize(const RotationConfig& config,
                    std::shared_ptr<DatabaseManager> db_manager,
                    std::shared_ptr<EvidenceManager> evidence_manager);

    RotationStats perform_rotation();

    RotationStats perform_full_rotation();

    void set_rotation_callback(RotationCallback callback) { rotation_callback_ = callback; }

    RotationStats get_last_rotation_stats() const;

    bool should_rotate() const;

    int64_t calculate_total_storage_size() const;

    void set_max_retention_days(int days) { config_.max_retention_days = days; }
    void set_max_storage_size_mb(int64_t size_mb) { config_.max_storage_size_mb = size_mb; }

private:
    int delete_old_alerts();
    int64_t delete_old_evidence_files();
    int64_t delete_oldest_evidence_until_size_ok();

    std::chrono::system_clock::time_point get_cutoff_time() const;

    RotationConfig config_;
    std::shared_ptr<DatabaseManager> db_manager_;
    std::shared_ptr<EvidenceManager> evidence_manager_;
    RotationCallback rotation_callback_;
    RotationStats last_stats_;
    mutable std::mutex stats_mutex_;
};

}

#endif
