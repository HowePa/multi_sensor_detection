# 标准头信息
std_msgs/Header header

# 推理元信息
string model_type
string task_name
float64 infer_time_ms

# 目标检测结果
vision_msgs/Detection2DArray detections

# 姿态估计结果
Pose2D[] poses

# 关联的传感器ID
string source_camera_id
