#include "logger/evidence_manager.hpp"
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <openssl/sha.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>

namespace fs = std::filesystem;

namespace logger
{

EvidenceManager::EvidenceManager()
    : max_cache_size_(100)
{
}

void EvidenceManager::initialize(const EvidenceConfig& config)
{
    config_ = config;

    try {
        fs::create_directories(config_.evidence_root_path);
    } catch (const fs::filesystem_error& e) {
    }
}

std::string EvidenceManager::save_evidence_image(const std::string& alert_id,
                                                  const sensor_msgs::msg::Image& image_msg)
{
    cv_bridge::CvImagePtr cv_ptr;
    try {
        cv_ptr = cv_bridge::toCvCopy(image_msg, sensor_msgs::image_encodings::BGR8);
    } catch (cv_bridge::Exception& e) {
        return "";
    }

    std::string file_path = generate_evidence_path(alert_id);

    fs::path p(file_path);
    try {
        fs::create_directories(p.parent_path());
    } catch (const fs::filesystem_error& e) {
        return "";
    }

    std::vector<int> params;
    if (config_.image_format == "jpg" || config_.image_format == "jpeg") {
        params.push_back(cv::IMWRITE_JPEG_QUALITY);
        params.push_back(config_.image_quality);
    } else if (config_.image_format == "png") {
        params.push_back(cv::IMWRITE_PNG_COMPRESSION);
        params.push_back(9);
    }

    if (!cv::imwrite(file_path, cv_ptr->image, params)) {
        return "";
    }

    if (config_.read_only_after_write) {
        set_file_readonly(file_path);
    }

    return file_path;
}

bool EvidenceManager::delete_evidence(const std::string& evidence_path)
{
    try {
        return fs::remove(evidence_path);
    } catch (...) {
        return false;
    }
}

EvidenceInfo EvidenceManager::get_evidence_info(const std::string& evidence_path)
{
    EvidenceInfo info;
    info.file_path = evidence_path;

    try {
        info.file_size = static_cast<int64_t>(fs::file_size(evidence_path));
        auto ftime = fs::last_write_time(evidence_path);
        auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
            ftime - fs::file_time_type::clock::now() + std::chrono::system_clock::now());
        info.created_time = sctp;
        info.hash = compute_file_hash(evidence_path);
    } catch (...) {
    }

    return info;
}

bool EvidenceManager::verify_evidence_hash(const std::string& evidence_path, const std::string& expected_hash)
{
    std::string actual_hash = compute_file_hash(evidence_path);
    return actual_hash == expected_hash;
}

std::string EvidenceManager::compute_file_hash(const std::string& file_path)
{
    std::ifstream file(file_path, std::ios::binary);
    if (!file.is_open()) {
        return "";
    }

    SHA256_CTX sha256;
    SHA256_Init(&sha256);

    char buffer[8192];
    while (file.read(buffer, sizeof(buffer))) {
        SHA256_Update(&sha256, buffer, file.gcount());
    }
    if (file.gcount() > 0) {
        SHA256_Update(&sha256, buffer, file.gcount());
    }

    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_Final(hash, &sha256);

    std::stringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }

    return ss.str();
}

int64_t EvidenceManager::get_total_evidence_size() const
{
    int64_t total_size = 0;
    try {
        for (const auto& entry : fs::recursive_directory_iterator(config_.evidence_root_path)) {
            if (entry.is_regular_file()) {
                total_size += static_cast<int64_t>(entry.file_size());
            }
        }
    } catch (...) {
    }
    return total_size;
}

void EvidenceManager::cleanup_old_evidence(const std::chrono::system_clock::time_point& cutoff_time)
{
    try {
        for (const auto& entry : fs::recursive_directory_iterator(config_.evidence_root_path)) {
            if (entry.is_regular_file()) {
                auto ftime = entry.last_write_time();
                auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                    ftime - fs::file_time_type::clock::now() + std::chrono::system_clock::now());
                if (sctp < cutoff_time) {
                    fs::remove(entry.path());
                }
            }
        }
    } catch (...) {
    }
}

std::vector<std::string> EvidenceManager::list_evidence_files(const std::string& date) const
{
    std::vector<std::string> files;
    
    std::string search_path = config_.evidence_root_path;
    if (!date.empty()) {
        search_path = config_.evidence_root_path + "/" + date;
    }

    try {
        for (const auto& entry : fs::recursive_directory_iterator(search_path)) {
            if (entry.is_regular_file()) {
                files.push_back(entry.path().string());
            }
        }
    } catch (...) {
    }

    std::sort(files.begin(), files.end(), std::greater<std::string>());
    return files;
}

void EvidenceManager::cache_image(const std::string& sensor_id, const sensor_msgs::msg::Image::SharedPtr image)
{
    std::lock_guard<std::mutex> lock(cache_mutex_);
    
    if (image_cache_.size() >= max_cache_size_) {
        auto oldest = cache_timestamp_.begin();
        image_cache_.erase(oldest->first);
        cache_timestamp_.erase(oldest);
    }
    
    image_cache_[sensor_id] = image;
    cache_timestamp_[sensor_id] = std::chrono::system_clock::now();
}

sensor_msgs::msg::Image::SharedPtr EvidenceManager::get_cached_image(const std::string& sensor_id)
{
    std::lock_guard<std::mutex> lock(cache_mutex_);
    
    auto it = image_cache_.find(sensor_id);
    if (it != image_cache_.end()) {
        return it->second;
    }
    return nullptr;
}

std::string EvidenceManager::generate_evidence_path(const std::string& alert_id)
{
    std::string date_str = get_current_date_string();
    
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();
    
    std::stringstream ss;
    ss << config_.evidence_root_path << "/" << date_str 
       << "/evidence_" << timestamp << "_" << alert_id.substr(0, 8) 
       << "." << config_.image_format;
    
    return ss.str();
}

std::string EvidenceManager::get_current_date_string() const
{
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::tm tm;
    localtime_r(&time_t, &tm);
    
    std::stringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%d");
    return ss.str();
}

bool EvidenceManager::set_file_readonly(const std::string& file_path)
{
    try {
        fs::permissions(file_path, 
                       fs::perms::owner_read | fs::perms::group_read | fs::perms::others_read,
                       fs::perm_options::replace);
        return true;
    } catch (...) {
        return false;
    }
}

}
