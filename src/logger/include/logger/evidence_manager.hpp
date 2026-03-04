#ifndef LOGGER__EVIDENCE_MANAGER_HPP_
#define LOGGER__EVIDENCE_MANAGER_HPP_

#include <string>
#include <memory>
#include <mutex>
#include <map>
#include <chrono>
#include <sensor_msgs/msg/image.hpp>

namespace logger
{

struct EvidenceConfig
{
    std::string evidence_root_path;
    std::string image_format;
    int image_quality;
    bool read_only_after_write;
    bool enable_hash_check;
};

struct EvidenceInfo
{
    std::string file_path;
    std::string hash;
    int64_t file_size;
    std::chrono::system_clock::time_point created_time;
};

class EvidenceManager
{
public:
    EvidenceManager();
    ~EvidenceManager() = default;

    void initialize(const EvidenceConfig& config);

    std::string save_evidence_image(const std::string& alert_id,
                                    const sensor_msgs::msg::Image& image_msg);

    bool delete_evidence(const std::string& evidence_path);

    EvidenceInfo get_evidence_info(const std::string& evidence_path);

    bool verify_evidence_hash(const std::string& evidence_path, const std::string& expected_hash);

    std::string compute_file_hash(const std::string& file_path);

    int64_t get_total_evidence_size() const;

    void cleanup_old_evidence(const std::chrono::system_clock::time_point& cutoff_time);

    std::vector<std::string> list_evidence_files(const std::string& date = "") const;

    void cache_image(const std::string& sensor_id, const sensor_msgs::msg::Image::SharedPtr image);
    sensor_msgs::msg::Image::SharedPtr get_cached_image(const std::string& sensor_id);

    std::string get_evidence_root_path() const { return config_.evidence_root_path; }

private:
    std::string generate_evidence_path(const std::string& alert_id);
    std::string get_current_date_string() const;
    bool set_file_readonly(const std::string& file_path);

    EvidenceConfig config_;
    std::mutex cache_mutex_;
    std::map<std::string, sensor_msgs::msg::Image::SharedPtr> image_cache_;
    std::map<std::string, std::chrono::system_clock::time_point> cache_timestamp_;
    size_t max_cache_size_;
};

}

#endif
