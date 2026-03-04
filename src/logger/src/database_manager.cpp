#include "logger/database_manager.hpp"
#include <openssl/sha.h>
#include <sqlite3.h>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <uuid/uuid.h>

namespace fs = std::filesystem;

namespace logger
{

DatabaseManager::DatabaseManager()
    : db_(nullptr)
    , is_connected_(false)
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::initialize(const std::string& database_path)
{
    database_path_ = database_path;

    fs::path db_path(database_path_);
    try {
        fs::create_directories(db_path.parent_path());
    } catch (const fs::filesystem_error& e) {
        return false;
    }

    int rc = sqlite3_open(database_path.c_str(), &db_);
    if (rc != SQLITE_OK) {
        return false;
    }

    if (!create_tables()) {
        sqlite3_close(db_);
        db_ = nullptr;
        return false;
    }

    if (!create_indexes()) {
        sqlite3_close(db_);
        db_ = nullptr;
        return false;
    }

    is_connected_ = true;
    return true;
}

void DatabaseManager::close()
{
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
        is_connected_ = false;
    }
}

bool DatabaseManager::create_tables()
{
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
            prev_hash TEXT DEFAULT NULL,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP
        )
    )";

    const char* create_alert_raw = R"(
        CREATE TABLE IF NOT EXISTS alert_raw_data (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            alert_id TEXT NOT NULL,
            raw_detections TEXT,
            sensor_status TEXT,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            FOREIGN KEY (alert_id) REFERENCES alert_main(alert_id)
        )
    )";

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

    const char* create_hash_chain = R"(
        CREATE TABLE IF NOT EXISTS hash_chain (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            alert_id TEXT NOT NULL,
            current_hash TEXT NOT NULL,
            prev_hash TEXT,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            FOREIGN KEY (alert_id) REFERENCES alert_main(alert_id)
        )
    )";

    return execute_sql(create_alert_main) &&
           execute_sql(create_alert_raw) &&
           execute_sql(create_system_log) &&
           execute_sql(create_hash_chain);
}

bool DatabaseManager::create_indexes()
{
    const char* indexes[] = {
        "CREATE INDEX IF NOT EXISTS idx_alert_timestamp ON alert_main(timestamp)",
        "CREATE INDEX IF NOT EXISTS idx_alert_level ON alert_main(alert_level)",
        "CREATE INDEX IF NOT EXISTS idx_alert_category ON alert_main(category)",
        "CREATE INDEX IF NOT EXISTS idx_alert_sensor ON alert_main(source_sensor_id)",
        "CREATE INDEX IF NOT EXISTS idx_hash_chain_alert ON hash_chain(alert_id)"
    };

    for (const char* idx : indexes) {
        if (!execute_sql(idx)) {
            return false;
        }
    }
    return true;
}

bool DatabaseManager::execute_sql(const std::string& sql)
{
    char* err_msg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err_msg);
    if (rc != SQLITE_OK) {
        sqlite3_free(err_msg);
        return false;
    }
    return true;
}

bool DatabaseManager::insert_alert(const AlertRecord& record)
{
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    if (!is_connected_) {
        return false;
    }

    std::string timestamp_str = time_to_string(record.timestamp);
    std::string prev_hash = get_last_hash();

    std::string hash_input = record.alert_id + timestamp_str + 
                             std::to_string(record.alert_level) +
                             record.description + prev_hash;
    
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(hash_input.c_str()), 
           hash_input.length(), hash);
    
    std::stringstream hash_ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        hash_ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    std::string current_hash = hash_ss.str();

    const char* sql = R"(
        INSERT INTO alert_main (alert_id, timestamp, alert_level, source_node, 
                               source_sensor_id, category, description, confidence,
                               has_evidence, evidence_path, data_hash, prev_hash)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
    )";

    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, record.alert_id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, timestamp_str.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 3, record.alert_level);
    sqlite3_bind_text(stmt, 4, record.source_node.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, record.source_sensor_id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, record.category.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, record.description.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 8, record.confidence);
    sqlite3_bind_int(stmt, 9, record.has_evidence ? 1 : 0);
    sqlite3_bind_text(stmt, 10, record.evidence_path.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 11, current_hash.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 12, prev_hash.c_str(), -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        return false;
    }

    const char* hash_sql = "INSERT INTO hash_chain (alert_id, current_hash, prev_hash) VALUES (?, ?, ?)";
    rc = sqlite3_prepare_v2(db_, hash_sql, -1, &stmt, nullptr);
    if (rc == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, record.alert_id.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, current_hash.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, prev_hash.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }

    last_hash_ = current_hash;
    return true;
}

bool DatabaseManager::update_alert_evidence(const std::string& alert_id, const std::string& evidence_path)
{
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    if (!is_connected_) {
        return false;
    }

    const char* sql = "UPDATE alert_main SET has_evidence = 1, evidence_path = ? WHERE alert_id = ?";
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, evidence_path.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, alert_id.c_str(), -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return rc == SQLITE_DONE;
}

bool DatabaseManager::delete_alert(const std::string& alert_id)
{
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    if (!is_connected_) {
        return false;
    }

    std::string sql = "DELETE FROM alert_raw_data WHERE alert_id = '" + alert_id + "'";
    execute_sql(sql);
    
    sql = "DELETE FROM hash_chain WHERE alert_id = '" + alert_id + "'";
    execute_sql(sql);
    
    sql = "DELETE FROM alert_main WHERE alert_id = '" + alert_id + "'";
    return execute_sql(sql);
}

std::vector<AlertRecord> DatabaseManager::query_alerts(const AlertQuery& query)
{
    std::vector<AlertRecord> results;
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    if (!is_connected_) {
        return results;
    }

    std::stringstream sql_ss;
    sql_ss << "SELECT alert_id, timestamp, alert_level, source_node, source_sensor_id, "
           << "category, description, confidence, has_evidence, evidence_path, data_hash "
           << "FROM alert_main WHERE 1=1";

    if (query.start_time.time_since_epoch().count() > 0) {
        sql_ss << " AND timestamp >= '" << time_to_string(query.start_time) << "'";
    }
    if (query.end_time.time_since_epoch().count() > 0) {
        sql_ss << " AND timestamp <= '" << time_to_string(query.end_time) << "'";
    }
    if (query.min_level >= 0) {
        sql_ss << " AND alert_level >= " << query.min_level;
    }
    if (query.max_level >= 0) {
        sql_ss << " AND alert_level <= " << query.max_level;
    }
    if (!query.category.empty()) {
        sql_ss << " AND category = '" << query.category << "'";
    }
    if (!query.source_sensor_id.empty()) {
        sql_ss << " AND source_sensor_id = '" << query.source_sensor_id << "'";
    }

    sql_ss << " ORDER BY timestamp DESC";
    
    if (query.limit > 0) {
        sql_ss << " LIMIT " << query.limit;
        if (query.offset > 0) {
            sql_ss << " OFFSET " << query.offset;
        }
    }

    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db_, sql_ss.str().c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        return results;
    }

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        AlertRecord record;
        record.alert_id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        record.timestamp = string_to_time(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        record.alert_level = sqlite3_column_int(stmt, 2);
        record.source_node = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        record.source_sensor_id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        record.category = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        record.description = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
        record.confidence = static_cast<float>(sqlite3_column_double(stmt, 7));
        record.has_evidence = sqlite3_column_int(stmt, 8) != 0;
        record.evidence_path = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 9));
        record.data_hash = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 10));
        results.push_back(record);
    }

    sqlite3_finalize(stmt);
    return results;
}

AlertRecord DatabaseManager::get_alert_by_id(const std::string& alert_id)
{
    AlertRecord record;
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    if (!is_connected_) {
        return record;
    }

    std::string sql = "SELECT alert_id, timestamp, alert_level, source_node, source_sensor_id, "
                      "category, description, confidence, has_evidence, evidence_path, data_hash "
                      "FROM alert_main WHERE alert_id = '" + alert_id + "'";

    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        return record;
    }

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        record.alert_id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        record.timestamp = string_to_time(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        record.alert_level = sqlite3_column_int(stmt, 2);
        record.source_node = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        record.source_sensor_id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        record.category = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        record.description = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
        record.confidence = static_cast<float>(sqlite3_column_double(stmt, 7));
        record.has_evidence = sqlite3_column_int(stmt, 8) != 0;
        record.evidence_path = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 9));
        record.data_hash = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 10));
    }

    sqlite3_finalize(stmt);
    return record;
}

AlertStatistics DatabaseManager::get_statistics(
    const std::chrono::system_clock::time_point& start_time,
    const std::chrono::system_clock::time_point& end_time)
{
    AlertStatistics stats = {};
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    if (!is_connected_) {
        return stats;
    }

    std::stringstream sql_ss;
    sql_ss << "SELECT COUNT(*), MIN(timestamp), MAX(timestamp) FROM alert_main WHERE 1=1";
    
    if (start_time.time_since_epoch().count() > 0) {
        sql_ss << " AND timestamp >= '" << time_to_string(start_time) << "'";
    }
    if (end_time.time_since_epoch().count() > 0) {
        sql_ss << " AND timestamp <= '" << time_to_string(end_time) << "'";
    }

    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db_, sql_ss.str().c_str(), -1, &stmt, nullptr);
    if (rc == SQLITE_OK && sqlite3_step(stmt) == SQLITE_ROW) {
        stats.total_count = sqlite3_column_int(stmt, 0);
        if (sqlite3_column_type(stmt, 1) != SQLITE_NULL) {
            stats.first_alert_time = string_to_time(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        }
        if (sqlite3_column_type(stmt, 2) != SQLITE_NULL) {
            stats.last_alert_time = string_to_time(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
        }
    }
    sqlite3_finalize(stmt);

    sql_ss.str("");
    sql_ss << "SELECT alert_level, COUNT(*) FROM alert_main WHERE 1=1";
    if (start_time.time_since_epoch().count() > 0) {
        sql_ss << " AND timestamp >= '" << time_to_string(start_time) << "'";
    }
    if (end_time.time_since_epoch().count() > 0) {
        sql_ss << " AND timestamp <= '" << time_to_string(end_time) << "'";
    }
    sql_ss << " GROUP BY alert_level";

    rc = sqlite3_prepare_v2(db_, sql_ss.str().c_str(), -1, &stmt, nullptr);
    if (rc == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            int level = sqlite3_column_int(stmt, 0);
            int count = sqlite3_column_int(stmt, 1);
            if (level >= 0 && level < 4) {
                stats.count_by_level[level] = count;
            }
        }
    }
    sqlite3_finalize(stmt);

    sql_ss.str("");
    sql_ss << "SELECT category, COUNT(*) FROM alert_main WHERE 1=1";
    if (start_time.time_since_epoch().count() > 0) {
        sql_ss << " AND timestamp >= '" << time_to_string(start_time) << "'";
    }
    if (end_time.time_since_epoch().count() > 0) {
        sql_ss << " AND timestamp <= '" << time_to_string(end_time) << "'";
    }
    sql_ss << " GROUP BY category";

    rc = sqlite3_prepare_v2(db_, sql_ss.str().c_str(), -1, &stmt, nullptr);
    if (rc == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            std::string category = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            int count = sqlite3_column_int(stmt, 1);
            stats.count_by_category[category] = count;
        }
    }
    sqlite3_finalize(stmt);

    return stats;
}

int DatabaseManager::count_alerts(const AlertQuery& query)
{
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    if (!is_connected_) {
        return 0;
    }

    std::stringstream sql_ss;
    sql_ss << "SELECT COUNT(*) FROM alert_main WHERE 1=1";

    if (query.start_time.time_since_epoch().count() > 0) {
        sql_ss << " AND timestamp >= '" << time_to_string(query.start_time) << "'";
    }
    if (query.end_time.time_since_epoch().count() > 0) {
        sql_ss << " AND timestamp <= '" << time_to_string(query.end_time) << "'";
    }
    if (query.min_level >= 0) {
        sql_ss << " AND alert_level >= " << query.min_level;
    }
    if (query.max_level >= 0) {
        sql_ss << " AND alert_level <= " << query.max_level;
    }
    if (!query.category.empty()) {
        sql_ss << " AND category = '" << query.category << "'";
    }

    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db_, sql_ss.str().c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        return 0;
    }

    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);

    return count;
}

bool DatabaseManager::delete_alerts_before(const std::chrono::system_clock::time_point& cutoff_time)
{
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    if (!is_connected_) {
        return false;
    }

    std::string cutoff_str = time_to_string(cutoff_time);
    
    std::string sql = "DELETE FROM alert_raw_data WHERE alert_id IN "
                      "(SELECT alert_id FROM alert_main WHERE timestamp < '" + cutoff_str + "')";
    execute_sql(sql);
    
    sql = "DELETE FROM hash_chain WHERE alert_id IN "
          "(SELECT alert_id FROM alert_main WHERE timestamp < '" + cutoff_str + "')";
    execute_sql(sql);
    
    sql = "DELETE FROM alert_main WHERE timestamp < '" + cutoff_str + "'";
    return execute_sql(sql);
}

std::string DatabaseManager::get_last_hash()
{
    if (!last_hash_.empty()) {
        return last_hash_;
    }

    const char* sql = "SELECT current_hash FROM hash_chain ORDER BY id DESC LIMIT 1";
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr);
    if (rc == SQLITE_OK && sqlite3_step(stmt) == SQLITE_ROW) {
        last_hash_ = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    }
    sqlite3_finalize(stmt);

    return last_hash_;
}

bool DatabaseManager::update_last_hash(const std::string& hash)
{
    last_hash_ = hash;
    return true;
}

bool DatabaseManager::insert_operation_log(const std::string& operator_name,
                                           const std::string& operation_type,
                                           const std::string& operation_content,
                                           bool success)
{
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    if (!is_connected_) {
        return false;
    }

    std::string timestamp_str = time_to_string(std::chrono::system_clock::now());
    
    std::string hash_input = operator_name + operation_type + operation_content + timestamp_str;
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(hash_input.c_str()), 
           hash_input.length(), hash);
    
    std::stringstream hash_ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        hash_ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }

    const char* sql = "INSERT INTO system_operation_log (timestamp, operator, operation_type, "
                      "operation_content, operation_result, data_hash) VALUES (?, ?, ?, ?, ?, ?)";
    
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, timestamp_str.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, operator_name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, operation_type.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, operation_content.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 5, success ? 1 : 0);
    sqlite3_bind_text(stmt, 6, hash_ss.str().c_str(), -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return rc == SQLITE_DONE;
}

int64_t DatabaseManager::get_database_size() const
{
    try {
        return static_cast<int64_t>(fs::file_size(database_path_));
    } catch (...) {
        return 0;
    }
}

std::string DatabaseManager::time_to_string(const std::chrono::system_clock::time_point& time) const
{
    auto time_t = std::chrono::system_clock::to_time_t(time);
    std::tm tm;
    localtime_r(&time_t, &tm);
    
    std::stringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::chrono::system_clock::time_point DatabaseManager::string_to_time(const std::string& time_str) const
{
    std::tm tm = {};
    std::istringstream ss(time_str);
    ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
    return std::chrono::system_clock::from_time_t(std::mktime(&tm));
}

std::string DatabaseManager::generate_uuid() const
{
    uuid_t uuid;
    uuid_generate(uuid);
    char uuid_str[37];
    uuid_unparse(uuid, uuid_str);
    return std::string(uuid_str);
}

}
