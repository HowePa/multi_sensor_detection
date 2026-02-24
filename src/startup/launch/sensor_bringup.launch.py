from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
import os
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    # Get package share directory
    pkg_share = get_package_share_directory('startup')
    config_dir = os.path.join(pkg_share, 'config')
    sensor_config = os.path.join(config_dir, 'sensor_manifest.yaml')

    # Declare launch arguments
    declare_sensor_config_arg = DeclareLaunchArgument(
        'sensor_config',
        default_value=sensor_config,
        description='Path to sensor manifest configuration file'
    )

    # Unified sensor node
    sensor_node = Node(
        package='sensor',
        executable='sensor_node',
        name='sensor_node',
        parameters=[
            {'sensors': ['cam_front', 'cam_back', 'lidar_main', 'gps_primary']},
            {'cam_front.device_path': '/dev/video0'},
            {'cam_front.width': 1920},
            {'cam_front.height': 1080},
            {'cam_front.fps': 30},
            {'cam_front.frame_id': 'camera_front_optical_frame'},
            {'cam_back.device_path': '/dev/video2'},
            {'cam_back.width': 1280},
            {'cam_back.height': 720},
            {'cam_back.fps': 15},
            {'cam_back.frame_id': 'camera_back_optical_frame'},
            {'lidar_main.frame_id': 'lidar_base_link'},
            {'lidar_main.connection_type': 'ethernet'},
            {'lidar_main.ip_address': '192.168.1.10'},
            {'gps_primary.device_path': '/dev/ttyUSB0'},
            {'gps_primary.baud_rate': 115200},
            {'gps_primary.frame_id': 'gps_antenna_link'},
            {'auto_reconnect': True},
            {'reconnect_max_attempts': 5}
        ],
        output='screen'
    )

    # Create launch description
    ld = LaunchDescription()

    # Add launch arguments
    ld.add_action(declare_sensor_config_arg)

    # Add nodes
    ld.add_action(sensor_node)

    return ld
