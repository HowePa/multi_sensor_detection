# 标准头信息
std_msgs/Header header

# 告警唯一UUID
string alert_id

# 告警级别定义
uint8 LEVEL_INFO = 0
uint8 LEVEL_WARNING = 1
uint8 LEVEL_ERROR = 2
uint8 LEVEL_CRITICAL = 3
uint8 level

# 告警来源信息
string source_node
string source_sensor_id

# 告警内容
string category
string description
float32 confidence

# 证据关联信息
bool has_evidence
string evidence_path
