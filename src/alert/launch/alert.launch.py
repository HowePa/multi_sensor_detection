import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    pkg_alert = get_package_share_directory('alert')
    
    config_file = os.path.join(pkg_alert, 'config', 'alert_rules.yaml')
    
    declare_config_file = DeclareLaunchArgument(
        'config_file',
        default_value=config_file,
        description='Path to alert rules configuration file'
    )
    
    declare_enable_alert = DeclareLaunchArgument(
        'enable_alert',
        default_value='true',
        description='Enable or disable alert generation'
    )
    
    declare_suppress_repeat = DeclareLaunchArgument(
        'suppress_repeat_alert',
        default_value='true',
        description='Suppress repeated alerts within interval'
    )
    
    declare_repeat_interval = DeclareLaunchArgument(
        'repeat_alert_interval_s',
        default_value='60',
        description='Interval in seconds for suppressing repeated alerts'
    )
    
    declare_publish_roi = DeclareLaunchArgument(
        'publish_roi_markers',
        default_value='true',
        description='Publish ROI markers for visualization'
    )
    
    alert_node = Node(
        package='alert',
        executable='alert_rule_engine_node',
        name='alert_rule_engine_node',
        output='screen',
        parameters=[{
            'config_file': LaunchConfiguration('config_file'),
            'enable_alert': LaunchConfiguration('enable_alert'),
            'suppress_repeat_alert': LaunchConfiguration('suppress_repeat_alert'),
            'repeat_alert_interval_s': LaunchConfiguration('repeat_alert_interval_s'),
            'publish_roi_markers': LaunchConfiguration('publish_roi_markers'),
            'anti_shake_window_ms': 500,
        }],
        remappings=[
            ('/perception/primary_object_detection/detections', '/perception/primary_object_detection/detections'),
            ('/system/device_status', '/system/device_status'),
            ('/system/sync_status', '/system/sync_status'),
            ('/system/alerts', '/system/alerts'),
        ]
    )
    
    return LaunchDescription([
        declare_config_file,
        declare_enable_alert,
        declare_suppress_repeat,
        declare_repeat_interval,
        declare_publish_roi,
        alert_node,
    ])
