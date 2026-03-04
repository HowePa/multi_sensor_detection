#ifndef ALERT__RULE_MANAGER_HPP_
#define ALERT__RULE_MANAGER_HPP_

#include "alert/alert_types.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <yaml-cpp/yaml.h>

namespace alert
{

class RuleManager
{
public:
    using RuleCallback = std::function<void(const AlertRule&)>;

    RuleManager() = default;
    ~RuleManager() = default;

    bool load_from_yaml(const std::string& yaml_path);

    bool load_from_string(const std::string& yaml_content);

    void add_rule(const AlertRule& rule);

    bool remove_rule(const std::string& rule_id);

    bool update_rule(const AlertRule& rule);

    bool enable_rule(const std::string& rule_id, bool enabled);

    AlertRule* get_rule(const std::string& rule_id);

    const AlertRule* get_rule(const std::string& rule_id) const;

    std::vector<AlertRule> get_all_rules() const;

    std::vector<AlertRule*> get_enabled_rules();

    std::vector<AlertRule*> get_rules_for_task(const std::string& task_name);

    std::vector<AlertRule*> get_rules_for_sensor(const std::string& sensor_id);

    size_t rule_count() const { return rules_.size(); }

    size_t enabled_rule_count() const;

    void set_rule_change_callback(RuleCallback callback) { rule_callback_ = callback; }

    void clear_all_rules();

    bool save_to_yaml(const std::string& yaml_path) const;

private:
    AlertRule parse_rule_from_yaml(const YAML::Node& node) const;

    YAML::Node rule_to_yaml(const AlertRule& rule) const;

    std::map<std::string, AlertRule> rules_;
    RuleCallback rule_callback_;
};

}

#endif
