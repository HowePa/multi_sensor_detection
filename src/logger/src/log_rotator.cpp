#include "logger/log_rotator.hpp"
#include "logger/database_manager.hpp"
#include "logger/evidence_manager.hpp"
#include <filesystem>
#include <algorithm>

namespace fs = std::filesystem;

namespace logger
{

LogRotator::LogRotator()
{
    last_stats_ = {};
}

void LogRotator::initialize(const RotationConfig& config,
                            std::shared_ptr<DatabaseManager> db_manager,
                            std::shared_ptr<EvidenceManager> evidence_manager)
{
    config_ = config;
    db_manager_ = db_manager;
    evidence_manager_ = evidence_manager;
}

RotationStats LogRotator::perform_rotation()
{
    RotationStats stats = {};
    
    if (!config_.enable_auto_rotation) {
        return stats;
    }

    stats.alerts_deleted = delete_old_alerts();
    stats.evidence_files_deleted = delete_old_evidence_files();
    stats.current_storage_size_mb = static_cast<double>(calculate_total_storage_size()) / (1024.0 * 1024.0);
    stats.last_rotation_time = std::chrono::system_clock::now();

    if (stats.current_storage_size_mb > config_.max_storage_size_mb) {
        int64_t additional_deleted = delete_oldest_evidence_until_size_ok();
        stats.evidence_files_deleted += additional_deleted;
        stats.current_storage_size_mb = static_cast<double>(calculate_total_storage_size()) / (1024.0 * 1024.0);
    }

    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        last_stats_ = stats;
    }

    if (rotation_callback_) {
        rotation_callback_(stats);
    }

    return stats;
}

RotationStats LogRotator::perform_full_rotation()
{
    RotationStats stats = {};
    
    stats.alerts_deleted = delete_old_alerts();
    stats.evidence_files_deleted = delete_old_evidence_files();

    int64_t additional_deleted = delete_oldest_evidence_until_size_ok();
    stats.evidence_files_deleted += additional_deleted;

    stats.current_storage_size_mb = static_cast<double>(calculate_total_storage_size()) / (1024.0 * 1024.0);
    stats.last_rotation_time = std::chrono::system_clock::now();

    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        last_stats_ = stats;
    }

    if (rotation_callback_) {
        rotation_callback_(stats);
    }

    return stats;
}

RotationStats LogRotator::get_last_rotation_stats() const
{
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return last_stats_;
}

bool LogRotator::should_rotate() const
{
    if (!config_.enable_auto_rotation) {
        return false;
    }

    double current_size_mb = static_cast<double>(calculate_total_storage_size()) / (1024.0 * 1024.0);
    
    if (current_size_mb >= config_.max_storage_size_mb * config_.storage_warning_threshold) {
        return true;
    }

    return false;
}

int64_t LogRotator::calculate_total_storage_size() const
{
    int64_t total_size = 0;

    if (db_manager_) {
        total_size += db_manager_->get_database_size();
    }

    if (evidence_manager_) {
        total_size += evidence_manager_->get_total_evidence_size();
    }

    return total_size;
}

int LogRotator::delete_old_alerts()
{
    if (!db_manager_) {
        return 0;
    }

    auto cutoff_time = get_cutoff_time();
    
    AlertQuery query;
    query.end_time = cutoff_time;
    int count_before = db_manager_->count_alerts(query);

    if (db_manager_->delete_alerts_before(cutoff_time)) {
        int count_after = db_manager_->count_alerts(query);
        return count_before - count_after;
    }

    return 0;
}

int64_t LogRotator::delete_old_evidence_files()
{
    if (!evidence_manager_) {
        return 0;
    }

    auto cutoff_time = get_cutoff_time();
    
    std::string evidence_path = evidence_manager_->get_evidence_root_path();
    int64_t files_deleted = 0;

    try {
        for (const auto& entry : fs::recursive_directory_iterator(evidence_path)) {
            if (entry.is_regular_file()) {
                auto ftime = entry.last_write_time();
                auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                    ftime - fs::file_time_type::clock::now() + std::chrono::system_clock::now());
                
                if (sctp < cutoff_time) {
                    if (fs::remove(entry.path())) {
                        files_deleted++;
                    }
                }
            }
        }
    } catch (...) {
    }

    evidence_manager_->cleanup_old_evidence(cutoff_time);

    return files_deleted;
}

int64_t LogRotator::delete_oldest_evidence_until_size_ok()
{
    if (!evidence_manager_) {
        return 0;
    }

    int64_t files_deleted = 0;
    int64_t max_size_bytes = static_cast<int64_t>(config_.max_storage_size_mb) * 1024 * 1024;

    while (calculate_total_storage_size() > max_size_bytes) {
        auto files = evidence_manager_->list_evidence_files();
        if (files.empty()) {
            break;
        }

        std::sort(files.begin(), files.end());

        bool deleted_any = false;
        for (const auto& file : files) {
            if (fs::remove(file)) {
                files_deleted++;
                deleted_any = true;
                break;
            }
        }

        if (!deleted_any) {
            break;
        }
    }

    return files_deleted;
}

std::chrono::system_clock::time_point LogRotator::get_cutoff_time() const
{
    return std::chrono::system_clock::now() - std::chrono::hours(24 * config_.max_retention_days);
}

}
