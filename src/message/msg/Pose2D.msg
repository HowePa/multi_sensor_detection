# 2D姿态消息
std_msgs/Header header

# 人体ID
int32 person_id

# 整体置信度
float32 confidence

# 关键点坐标 (x, y 交替存储)
float32[] keypoints_xy

# 关键点置信度
float32[] keypoint_scores
