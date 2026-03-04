#ifndef ALERT__ALERT_TYPES_HPP_
#define ALERT__ALERT_TYPES_HPP_

#include <string>
#include <vector>
#include <cstdint>

namespace alert
{

enum class AlertLevel : uint8_t
{
    INFO = 0,
    WARNING = 1,
    ERROR = 2,
    CRITICAL = 3
};

enum class AlertCategory : uint8_t
{
    INTRUSION,
    DEVICE_FAULT,
    VEHICLE,
    SYSTEM,
    CUSTOM
};

struct ROI
{
    int x;
    int y;
    int width;
    int height;

    ROI() : x(0), y(0), width(0), height(0) {}
    ROI(int x_, int y_, int width_, int height_)
        : x(x_), y(y_), width(width_), height(height_) {}

    bool contains(int px, int py, int pw, int ph) const
    {
        return px >= x && py >= y && (px + pw) <= (x + width) && (py + ph) <= (y + height);
    }

    bool is_valid() const { return width > 0 && height > 0; }
};

struct AlertRule
{
    std::string id;
    bool enabled;
    std::string description;
    std::string source_task;
    std::string source_sensor;
    std::string class_name;
    float min_confidence;
    ROI roi;
    bool has_roi;
    int min_target_count;
    AlertLevel alert_level;
    std::string alert_category;
    bool capture_evidence;
    std::string alert_description;

    AlertRule()
        : enabled(true)
        , min_confidence(0.5f)
        , has_roi(false)
        , min_target_count(1)
        , alert_level(AlertLevel::INFO)
        , capture_evidence(false)
    {}
};

struct AlertContext
{
    std::string rule_id;
    int target_count;
    float max_confidence;
    std::string source_sensor_id;
    std::string source_task;
    int64_t timestamp_ns;

    AlertContext()
        : target_count(0)
        , max_confidence(0.0f)
        , timestamp_ns(0)
    {}
};

inline std::string alert_level_to_string(AlertLevel level)
{
    switch (level)
    {
        case AlertLevel::INFO: return "INFO";
        case AlertLevel::WARNING: return "WARNING";
        case AlertLevel::ERROR: return "ERROR";
        case AlertLevel::CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

inline AlertLevel string_to_alert_level(const std::string& str)
{
    if (str == "INFO" || str == "info") return AlertLevel::INFO;
    if (str == "WARNING" || str == "warning") return AlertLevel::WARNING;
    if (str == "ERROR" || str == "error") return AlertLevel::ERROR;
    if (str == "CRITICAL" || str == "critical") return AlertLevel::CRITICAL;
    return AlertLevel::INFO;
}

}

#endif
