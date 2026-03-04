#include <gtest/gtest.h>
#include "logger/database_manager.hpp"
#include "logger/evidence_manager.hpp"
#include <filesystem>
#include <fstream>
#include <chrono>

namespace fs = std::filesystem;

class DatabaseManagerTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        test_db_path_ = "/tmp/test_audit_log.db";
        
        fs::remove(test_db_path_);
    }

    void TearDown() override
    {
        fs::remove(test_db_path_);
    }

    std::string test_db_path_;
};

TEST_F(DatabaseManagerTest, InitializeDatabase)
{
    logger::DatabaseManager db;
    EXPECT_TRUE(db.initialize(test_db_path_));
    EXPECT_TRUE(db.is_connected());
    db.close();
    EXPECT_FALSE(db.is_connected());
}

TEST_F(DatabaseManagerTest, InsertAlert)
{
    logger::DatabaseManager db;
    ASSERT_TRUE(db.initialize(test_db_path_));

    logger::AlertRecord record;
    record.alert_id = "test_alert_001";
    record.timestamp = std::chrono::system_clock::now();
    record.alert_level = 2;
    record.source_node = "test_node";
    record.source_sensor_id = "cam_front";
    record.category = "INTRUSION";
    record.description = "Test alert description";
    record.confidence = 0.85f;
    record.has_evidence = false;

    EXPECT_TRUE(db.insert_alert(record));

    logger::AlertRecord retrieved = db.get_alert_by_id("test_alert_001");
    EXPECT_EQ(retrieved.alert_id, "test_alert_001");
    EXPECT_EQ(retrieved.alert_level, 2);
    EXPECT_EQ(retrieved.source_node, "test_node");
    EXPECT_EQ(retrieved.category, "INTRUSION");
    EXPECT_FLOAT_EQ(retrieved.confidence, 0.85f);

    db.close();
}

TEST_F(DatabaseManagerTest, QueryAlerts)
{
    logger::DatabaseManager db;
    ASSERT_TRUE(db.initialize(test_db_path_));

    for (int i = 0; i < 5; i++) {
        logger::AlertRecord record;
        record.alert_id = "test_alert_" + std::to_string(i);
        record.timestamp = std::chrono::system_clock::now();
        record.alert_level = i % 4;
        record.source_node = "test_node";
        record.source_sensor_id = "cam_front";
        record.category = "TEST";
        record.description = "Test alert " + std::to_string(i);
        record.confidence = 0.5f;
        record.has_evidence = false;
        db.insert_alert(record);
    }

    logger::AlertQuery query;
    query.limit = 10;
    
    auto results = db.query_alerts(query);
    EXPECT_EQ(results.size(), 5);

    query.min_level = 2;
    query.max_level = 3;
    results = db.query_alerts(query);
    EXPECT_EQ(results.size(), 2);

    db.close();
}

TEST_F(DatabaseManagerTest, DeleteAlertsBefore)
{
    logger::DatabaseManager db;
    ASSERT_TRUE(db.initialize(test_db_path_));

    auto now = std::chrono::system_clock::now();
    
    for (int i = 0; i < 3; i++) {
        logger::AlertRecord record;
        record.alert_id = "old_alert_" + std::to_string(i);
        record.timestamp = now - std::chrono::hours(48);
        record.alert_level = 1;
        record.source_node = "test_node";
        record.source_sensor_id = "cam_front";
        record.category = "OLD";
        record.description = "Old alert";
        record.confidence = 0.5f;
        record.has_evidence = false;
        db.insert_alert(record);
    }

    for (int i = 0; i < 2; i++) {
        logger::AlertRecord record;
        record.alert_id = "new_alert_" + std::to_string(i);
        record.timestamp = now;
        record.alert_level = 1;
        record.source_node = "test_node";
        record.source_sensor_id = "cam_front";
        record.category = "NEW";
        record.description = "New alert";
        record.confidence = 0.5f;
        record.has_evidence = false;
        db.insert_alert(record);
    }

    auto cutoff = now - std::chrono::hours(24);
    EXPECT_TRUE(db.delete_alerts_before(cutoff));

    logger::AlertQuery query;
    query.limit = 10;
    auto results = db.query_alerts(query);
    EXPECT_EQ(results.size(), 2);

    db.close();
}

TEST_F(DatabaseManagerTest, GetStatistics)
{
    logger::DatabaseManager db;
    ASSERT_TRUE(db.initialize(test_db_path_));

    auto now = std::chrono::system_clock::now();
    
    for (int i = 0; i < 10; i++) {
        logger::AlertRecord record;
        record.alert_id = "stat_alert_" + std::to_string(i);
        record.timestamp = now - std::chrono::hours(i);
        record.alert_level = i % 4;
        record.source_node = "test_node";
        record.source_sensor_id = "cam_front";
        record.category = i < 5 ? "CAT_A" : "CAT_B";
        record.description = "Statistics test";
        record.confidence = 0.5f;
        record.has_evidence = false;
        db.insert_alert(record);
    }

    auto start = now - std::chrono::hours(12);
    auto end = now;
    auto stats = db.get_statistics(start, end);

    EXPECT_EQ(stats.total_count, 10);
    EXPECT_EQ(stats.count_by_category["CAT_A"], 5);
    EXPECT_EQ(stats.count_by_category["CAT_B"], 5);

    db.close();
}

TEST_F(DatabaseManagerTest, ChainHash)
{
    logger::DatabaseManager db;
    ASSERT_TRUE(db.initialize(test_db_path_));

    logger::AlertRecord record1;
    record1.alert_id = "hash_test_1";
    record1.timestamp = std::chrono::system_clock::now();
    record1.alert_level = 1;
    record1.source_node = "test_node";
    record1.source_sensor_id = "cam_front";
    record1.category = "TEST";
    record1.description = "First alert";
    record1.confidence = 0.5f;
    record1.has_evidence = false;
    
    EXPECT_TRUE(db.insert_alert(record1));
    std::string hash1 = db.get_last_hash();
    EXPECT_FALSE(hash1.empty());

    logger::AlertRecord record2;
    record2.alert_id = "hash_test_2";
    record2.timestamp = std::chrono::system_clock::now();
    record2.alert_level = 2;
    record2.source_node = "test_node";
    record2.source_sensor_id = "cam_front";
    record2.category = "TEST";
    record2.description = "Second alert";
    record2.confidence = 0.5f;
    record2.has_evidence = false;
    
    EXPECT_TRUE(db.insert_alert(record2));
    std::string hash2 = db.get_last_hash();
    EXPECT_NE(hash1, hash2);

    db.close();
}

class EvidenceManagerTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        test_evidence_path_ = "/tmp/test_evidence";
        fs::remove_all(test_evidence_path_);
        fs::create_directories(test_evidence_path_);
    }

    void TearDown() override
    {
        fs::remove_all(test_evidence_path_);
    }

    std::string test_evidence_path_;
};

TEST_F(EvidenceManagerTest, InitializeEvidenceManager)
{
    logger::EvidenceManager manager;
    logger::EvidenceConfig config;
    config.evidence_root_path = test_evidence_path_;
    config.image_format = "jpg";
    config.image_quality = 85;
    config.read_only_after_write = false;
    config.enable_hash_check = true;

    manager.initialize(config);
    EXPECT_EQ(manager.get_evidence_root_path(), test_evidence_path_);
}

TEST_F(EvidenceManagerTest, ComputeFileHash)
{
    logger::EvidenceManager manager;
    logger::EvidenceConfig config;
    config.evidence_root_path = test_evidence_path_;
    manager.initialize(config);

    std::string test_file = test_evidence_path_ + "/test_file.txt";
    std::ofstream ofs(test_file);
    ofs << "Test content for hash computation";
    ofs.close();

    std::string hash = manager.compute_file_hash(test_file);
    EXPECT_FALSE(hash.empty());
    EXPECT_EQ(hash.length(), 64);

    std::string hash2 = manager.compute_file_hash(test_file);
    EXPECT_EQ(hash, hash2);
}

TEST_F(EvidenceManagerTest, GetTotalEvidenceSize)
{
    logger::EvidenceManager manager;
    logger::EvidenceConfig config;
    config.evidence_root_path = test_evidence_path_;
    manager.initialize(config);

    std::ofstream f1(test_evidence_path_ + "/file1.txt");
    f1 << "Content 1";
    f1.close();
    
    std::ofstream f2(test_evidence_path_ + "/file2.txt");
    f2 << "Content 2";
    f2.close();

    int64_t size = manager.get_total_evidence_size();
    EXPECT_GT(size, 0);
}

TEST_F(EvidenceManagerTest, ListEvidenceFiles)
{
    logger::EvidenceManager manager;
    logger::EvidenceConfig config;
    config.evidence_root_path = test_evidence_path_;
    manager.initialize(config);

    fs::create_directories(test_evidence_path_ + "/2024-01-01");
    
    std::ofstream e1(test_evidence_path_ + "/2024-01-01/evidence_1.jpg");
    e1.close();
    
    std::ofstream e2(test_evidence_path_ + "/2024-01-01/evidence_2.jpg");
    e2.close();

    auto files = manager.list_evidence_files();
    EXPECT_EQ(files.size(), 2);

    files = manager.list_evidence_files("2024-01-01");
    EXPECT_EQ(files.size(), 2);
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
