#include <gtest/gtest.h>
#include "alert/rule_manager.hpp"
#include "alert/alert_types.hpp"
#include <fstream>
#include <filesystem>

class RuleManagerTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        test_yaml_content = R"(
rules:
  - id: "test_rule_1"
    enabled: true
    description: "Test rule 1"
    source_task: "test_task"
    source_sensor: "test_sensor"
    class_name: "person"
    min_confidence: 0.7
    roi: [100, 100, 500, 400]
    min_target_count: 1
    alert_level: "ERROR"
    alert_category: "TEST"
    capture_evidence: false
    alert_description: "Test alert description"
)";
    }

    std::string test_yaml_content;
};

TEST_F(RuleManagerTest, AddRule)
{
    alert::RuleManager manager;
    alert::AlertRule rule;
    rule.id = "test_rule";
    rule.enabled = true;
    rule.description = "Test rule";
    rule.alert_level = alert::AlertLevel::WARNING;

    manager.add_rule(rule);

    EXPECT_EQ(manager.rule_count(), 1);
    
    const alert::AlertRule* retrieved = manager.get_rule("test_rule");
    ASSERT_NE(retrieved, nullptr);
    EXPECT_EQ(retrieved->id, "test_rule");
    EXPECT_EQ(retrieved->alert_level, alert::AlertLevel::WARNING);
}

TEST_F(RuleManagerTest, RemoveRule)
{
    alert::RuleManager manager;
    alert::AlertRule rule;
    rule.id = "test_rule";

    manager.add_rule(rule);
    EXPECT_EQ(manager.rule_count(), 1);

    EXPECT_TRUE(manager.remove_rule("test_rule"));
    EXPECT_EQ(manager.rule_count(), 0);
    EXPECT_FALSE(manager.remove_rule("nonexistent"));
}

TEST_F(RuleManagerTest, UpdateRule)
{
    alert::RuleManager manager;
    alert::AlertRule rule;
    rule.id = "test_rule";
    rule.description = "Original";

    manager.add_rule(rule);

    alert::AlertRule updated;
    updated.id = "test_rule";
    updated.description = "Updated";
    updated.enabled = false;

    EXPECT_TRUE(manager.update_rule(updated));
    
    const alert::AlertRule* retrieved = manager.get_rule("test_rule");
    ASSERT_NE(retrieved, nullptr);
    EXPECT_EQ(retrieved->description, "Updated");
    EXPECT_FALSE(retrieved->enabled);
}

TEST_F(RuleManagerTest, EnableDisableRule)
{
    alert::RuleManager manager;
    alert::AlertRule rule;
    rule.id = "test_rule";
    rule.enabled = true;

    manager.add_rule(rule);

    EXPECT_TRUE(manager.enable_rule("test_rule", false));
    EXPECT_FALSE(manager.get_rule("test_rule")->enabled);

    EXPECT_TRUE(manager.enable_rule("test_rule", true));
    EXPECT_TRUE(manager.get_rule("test_rule")->enabled);

    EXPECT_FALSE(manager.enable_rule("nonexistent", true));
}

TEST_F(RuleManagerTest, LoadFromString)
{
    alert::RuleManager manager;
    EXPECT_TRUE(manager.load_from_string(test_yaml_content));

    EXPECT_EQ(manager.rule_count(), 1);
    
    const alert::AlertRule* rule = manager.get_rule("test_rule_1");
    ASSERT_NE(rule, nullptr);
    EXPECT_EQ(rule->description, "Test rule 1");
    EXPECT_EQ(rule->class_name, "person");
    EXPECT_FLOAT_EQ(rule->min_confidence, 0.7f);
    EXPECT_TRUE(rule->has_roi);
    EXPECT_EQ(rule->roi.x, 100);
    EXPECT_EQ(rule->roi.y, 100);
    EXPECT_EQ(rule->roi.width, 500);
    EXPECT_EQ(rule->roi.height, 400);
}

TEST_F(RuleManagerTest, GetEnabledRules)
{
    alert::RuleManager manager;
    
    alert::AlertRule rule1;
    rule1.id = "rule1";
    rule1.enabled = true;
    
    alert::AlertRule rule2;
    rule2.id = "rule2";
    rule2.enabled = false;
    
    alert::AlertRule rule3;
    rule3.id = "rule3";
    rule3.enabled = true;

    manager.add_rule(rule1);
    manager.add_rule(rule2);
    manager.add_rule(rule3);

    auto enabled = manager.get_enabled_rules();
    EXPECT_EQ(enabled.size(), 2);
    EXPECT_EQ(manager.enabled_rule_count(), 2);
}

TEST_F(RuleManagerTest, GetRulesForTask)
{
    alert::RuleManager manager;
    
    alert::AlertRule rule1;
    rule1.id = "rule1";
    rule1.enabled = true;
    rule1.source_task = "task_a";
    
    alert::AlertRule rule2;
    rule2.id = "rule2";
    rule2.enabled = true;
    rule2.source_task = "task_b";
    
    alert::AlertRule rule3;
    rule3.id = "rule3";
    rule3.enabled = false;
    rule3.source_task = "task_a";

    manager.add_rule(rule1);
    manager.add_rule(rule2);
    manager.add_rule(rule3);

    auto rules_for_a = manager.get_rules_for_task("task_a");
    EXPECT_EQ(rules_for_a.size(), 1);
    EXPECT_EQ(rules_for_a[0]->id, "rule1");
}

TEST_F(RuleManagerTest, ClearAllRules)
{
    alert::RuleManager manager;
    
    alert::AlertRule rule;
    rule.id = "test";
    manager.add_rule(rule);
    
    EXPECT_EQ(manager.rule_count(), 1);
    
    manager.clear_all_rules();
    EXPECT_EQ(manager.rule_count(), 0);
}

class AlertTypesTest : public ::testing::Test
{
};

TEST_F(AlertTypesTest, AlertLevelToString)
{
    EXPECT_EQ(alert::alert_level_to_string(alert::AlertLevel::INFO), "INFO");
    EXPECT_EQ(alert::alert_level_to_string(alert::AlertLevel::WARNING), "WARNING");
    EXPECT_EQ(alert::alert_level_to_string(alert::AlertLevel::ERROR), "ERROR");
    EXPECT_EQ(alert::alert_level_to_string(alert::AlertLevel::CRITICAL), "CRITICAL");
}

TEST_F(AlertTypesTest, StringToAlertLevel)
{
    EXPECT_EQ(alert::string_to_alert_level("INFO"), alert::AlertLevel::INFO);
    EXPECT_EQ(alert::string_to_alert_level("WARNING"), alert::AlertLevel::WARNING);
    EXPECT_EQ(alert::string_to_alert_level("ERROR"), alert::AlertLevel::ERROR);
    EXPECT_EQ(alert::string_to_alert_level("CRITICAL"), alert::AlertLevel::CRITICAL);
    EXPECT_EQ(alert::string_to_alert_level("unknown"), alert::AlertLevel::INFO);
}

TEST_F(AlertTypesTest, ROIContains)
{
    alert::ROI roi(100, 100, 200, 200);
    
    EXPECT_TRUE(roi.contains(150, 150, 50, 50));
    EXPECT_TRUE(roi.contains(100, 100, 200, 200));
    EXPECT_FALSE(roi.contains(50, 50, 50, 50));
    EXPECT_FALSE(roi.contains(250, 250, 50, 50));
}

TEST_F(AlertTypesTest, ROIIsValid)
{
    alert::ROI valid_roi(0, 0, 100, 100);
    EXPECT_TRUE(valid_roi.is_valid());
    
    alert::ROI invalid_roi(0, 0, 0, 0);
    EXPECT_FALSE(invalid_roi.is_valid());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
