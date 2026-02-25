# 标准头信息
std_msgs/Header header

# 同步组名称
string sync_group_name

# 同步的图像数据列表
sensor_msgs/Image[] images
string[] camera_ids

# 同步的雷达点云数据
sensor_msgs/PointCloud2 lidar_pointcloud
string lidar_id

# 同步的GPS数据
sensor_msgs/NavSatFix gps_fix
string gps_id
