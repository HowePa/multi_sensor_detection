#ifndef LOGGER__DATABASE_MANAGER_HPP_
#define LOGGER__DATABASE_MANAGER_HPP_

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <mutex>
#include <sqlite3.h>
#include <chrono>

namespace logger
{

struct AlertRecord
{
    std::string alert_id;
    std::chrono::system_clock::time_point timestamp;
    uint8_t alert_level;
    std::string source_node;
    std::string source_sensor_id;
    std::string category;
    std::string description;
    float confidence;
    bool has_evidence;
    std::string evidence_path;
    std::string data_hash;
    std::string raw_detections;
    std::string sensor_status;
};

struct AlertQuery
{
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    int min_level;
    int max_level;
    std::string category;
    std::string source_sensor_id;
    int limit;
    int offset;
};

struct AlertStatistics
{
    int total_count;
    int count_by_level[4];
    std::map<std::string, int> count_by_category;
    std::map<std::string, int> count_by_sensor;
    std::chrono::system_clock::time_point first_alert_time;
    std::chrono::system_clock::time_point last_alert_time;
};

class DatabaseManager
{
public:
    DatabaseManager();
    ~DatabaseManager();

    bool initialize(const std::string& database_path);
    void close();

    bool is_connected() const { return is_connected_; }

    bool insert_alert(const AlertRecord& record);
    bool update_alert_evidence(const std::string& alert_id, const std::string& evidence_path);
    bool delete_alert(const std::string& alert_id);

    std::vector<AlertRecord> query_alerts(const AlertQuery& query);
    AlertRecord get_alert_by_id(const std::string& alert_id);
    
    AlertStatistics get_statistics(const std::chrono::system_clock::time_point& start_time,
                                    const std::chrono::system_clock::time_point& end_time);

    int count_alerts(const AlertQuery& query);
    
    bool delete_alerts_before(const std::chrono::system_clock::time_point& cutoff_time);
    
    std::string get_last_hash();
    bool update_last_hash(const std::string& hash);

    bool insert_operation_log(const std::string& operator_name,
                              const std::string& operation_type,
                              const std::string& operation_content,
                              bool success);

    std::string get_database_path() const { return database_path_; }
    int64_t get_database_size() const;

private:
    bool create_tables();
    bool create_indexes();
    bool execute_sql(const std::string& sql);
    
    std::string time_to_string(const std::chrono::system_clock::time_point& time) const;
    std::chrono::system_clock::time_point string_to_time(const std::string& time_str) const;
    
    std::string generate_uuid() const;

    sqlite3* db_;
    std::string database_path_;
    bool is_connected_;
    std::mutex db_mutex_;
    std::string last_hash_;
};

}

#endif
