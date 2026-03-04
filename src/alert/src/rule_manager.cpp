#include "alert/rule_manager.hpp"
#include <fstream>
#include <iostream>

namespace alert
{

bool RuleManager::load_from_yaml(const std::string& yaml_path)
{
    try
    {
        YAML::Node config = YAML::LoadFile(yaml_path);
        
        if (!config["rules"])
        {
            return false;
        }

        const YAML::Node& rules_node = config["rules"];
        for (const auto& rule_node : rules_node)
        {
            AlertRule rule = parse_rule_from_yaml(rule_node);
            if (!rule.id.empty())
            {
                rules_[rule.id] = rule;
                if (rule_callback_)
                {
                    rule_callback_(rule);
                }
            }
        }
        return true;
    }
    catch (const YAML::Exception& e)
    {
        return false;
    }
}

bool RuleManager::load_from_string(const std::string& yaml_content)
{
    try
    {
        YAML::Node config = YAML::Load(yaml_content);
        
        if (!config["rules"])
        {
            return false;
        }

        const YAML::Node& rules_node = config["rules"];
        for (const auto& rule_node : rules_node)
        {
            AlertRule rule = parse_rule_from_yaml(rule_node);
            if (!rule.id.empty())
            {
                rules_[rule.id] = rule;
            }
        }
        return true;
    }
    catch (const YAML::Exception& e)
    {
        return false;
    }
}

void RuleManager::add_rule(const AlertRule& rule)
{
    rules_[rule.id] = rule;
    if (rule_callback_)
    {
        rule_callback_(rule);
    }
}

bool RuleManager::remove_rule(const std::string& rule_id)
{
    auto it = rules_.find(rule_id);
    if (it != rules_.end())
    {
        rules_.erase(it);
        return true;
    }
    return false;
}

bool RuleManager::update_rule(const AlertRule& rule)
{
    auto it = rules_.find(rule.id);
    if (it != rules_.end())
    {
        it->second = rule;
        if (rule_callback_)
        {
            rule_callback_(rule);
        }
        return true;
    }
    return false;
}

bool RuleManager::enable_rule(const std::string& rule_id, bool enabled)
{
    auto it = rules_.find(rule_id);
    if (it != rules_.end())
    {
        it->second.enabled = enabled;
        return true;
    }
    return false;
}

AlertRule* RuleManager::get_rule(const std::string& rule_id)
{
    auto it = rules_.find(rule_id);
    if (it != rules_.end())
    {
        return &(it->second);
    }
    return nullptr;
}

const AlertRule* RuleManager::get_rule(const std::string& rule_id) const
{
    auto it = rules_.find(rule_id);
    if (it != rules_.end())
    {
        return &(it->second);
    }
    return nullptr;
}

std::vector<AlertRule> RuleManager::get_all_rules() const
{
    std::vector<AlertRule> result;
    result.reserve(rules_.size());
    for (const auto& pair : rules_)
    {
        result.push_back(pair.second);
    }
    return result;
}

std::vector<AlertRule*> RuleManager::get_enabled_rules()
{
    std::vector<AlertRule*> result;
    for (auto& pair : rules_)
    {
        if (pair.second.enabled)
        {
            result.push_back(&(pair.second));
        }
    }
    return result;
}

std::vector<AlertRule*> RuleManager::get_rules_for_task(const std::string& task_name)
{
    std::vector<AlertRule*> result;
    for (auto& pair : rules_)
    {
        if (pair.second.enabled && pair.second.source_task == task_name)
        {
            result.push_back(&(pair.second));
        }
    }
    return result;
}

std::vector<AlertRule*> RuleManager::get_rules_for_sensor(const std::string& sensor_id)
{
    std::vector<AlertRule*> result;
    for (auto& pair : rules_)
    {
        if (pair.second.enabled && pair.second.source_sensor == sensor_id)
        {
            result.push_back(&(pair.second));
        }
    }
    return result;
}

size_t RuleManager::enabled_rule_count() const
{
    size_t count = 0;
    for (const auto& pair : rules_)
    {
        if (pair.second.enabled)
        {
            ++count;
        }
    }
    return count;
}

void RuleManager::clear_all_rules()
{
    rules_.clear();
}

bool RuleManager::save_to_yaml(const std::string& yaml_path) const
{
    try
    {
        YAML::Emitter out;
        out << YAML::BeginMap;
        out << YAML::Key << "rules";
        out << YAML::BeginSeq;
        
        for (const auto& pair : rules_)
        {
            out << rule_to_yaml(pair.second);
        }
        
        out << YAML::EndSeq;
        out << YAML::EndMap;

        std::ofstream fout(yaml_path);
        if (!fout.is_open())
        {
            return false;
        }
        fout << out.c_str();
        fout.close();
        return true;
    }
    catch (const YAML::Exception& e)
    {
        return false;
    }
}

AlertRule RuleManager::parse_rule_from_yaml(const YAML::Node& node) const
{
    AlertRule rule;
    
    if (node["id"])
    {
        rule.id = node["id"].as<std::string>();
    }
    
    if (node["enabled"])
    {
        rule.enabled = node["enabled"].as<bool>();
    }
    
    if (node["description"])
    {
        rule.description = node["description"].as<std::string>();
    }
    
    if (node["source_task"])
    {
        rule.source_task = node["source_task"].as<std::string>();
    }
    
    if (node["source_sensor"])
    {
        rule.source_sensor = node["source_sensor"].as<std::string>();
    }
    
    if (node["class_name"])
    {
        rule.class_name = node["class_name"].as<std::string>();
    }
    
    if (node["min_confidence"])
    {
        rule.min_confidence = node["min_confidence"].as<float>();
    }
    
    if (node["roi"])
    {
        const YAML::Node& roi_node = node["roi"];
        if (roi_node.IsSequence() && roi_node.size() >= 4)
        {
            rule.roi.x = roi_node[0].as<int>();
            rule.roi.y = roi_node[1].as<int>();
            rule.roi.width = roi_node[2].as<int>();
            rule.roi.height = roi_node[3].as<int>();
            rule.has_roi = true;
        }
    }
    
    if (node["min_target_count"])
    {
        rule.min_target_count = node["min_target_count"].as<int>();
    }
    
    if (node["alert_level"])
    {
        rule.alert_level = string_to_alert_level(node["alert_level"].as<std::string>());
    }
    
    if (node["alert_category"])
    {
        rule.alert_category = node["alert_category"].as<std::string>();
    }
    
    if (node["capture_evidence"])
    {
        rule.capture_evidence = node["capture_evidence"].as<bool>();
    }
    
    if (node["alert_description"])
    {
        rule.alert_description = node["alert_description"].as<std::string>();
    }
    
    return rule;
}

YAML::Node RuleManager::rule_to_yaml(const AlertRule& rule) const
{
    YAML::Node node;
    node["id"] = rule.id;
    node["enabled"] = rule.enabled;
    node["description"] = rule.description;
    node["source_task"] = rule.source_task;
    node["source_sensor"] = rule.source_sensor;
    node["class_name"] = rule.class_name;
    node["min_confidence"] = rule.min_confidence;
    
    if (rule.has_roi)
    {
        node["roi"] = YAML::Node(YAML::NodeType::Sequence);
        node["roi"].push_back(rule.roi.x);
        node["roi"].push_back(rule.roi.y);
        node["roi"].push_back(rule.roi.width);
        node["roi"].push_back(rule.roi.height);
    }
    
    node["min_target_count"] = rule.min_target_count;
    node["alert_level"] = alert_level_to_string(rule.alert_level);
    node["alert_category"] = rule.alert_category;
    node["capture_evidence"] = rule.capture_evidence;
    node["alert_description"] = rule.alert_description;
    
    return node;
}

}
