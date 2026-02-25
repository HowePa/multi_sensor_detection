from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument, OpaqueFunction
from launch.substitutions import LaunchConfiguration
import os
import yaml
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    pkg_share = get_package_share_directory('coordinator')
    default_config = os.path.join(pkg_share, 'config', 'coordinator_config.yaml')
    
    declared_arguments = [
        DeclareLaunchArgument('config_file', default_value=default_config,
            description='YAML configuration file path for coordinator'),
        
        DeclareLaunchArgument('sync_group_name', default_value='main_perception_group',
            description='Sync group name'),
        DeclareLaunchArgument('master_sensor', default_value='cam_front',
            description='Master sensor for synchronization'),
        DeclareLaunchArgument('sync_window_ms', default_value='50',
            description='Synchronization window in milliseconds'),
        DeclareLaunchArgument('max_drop_rate', default_value='0.1',
            description='Maximum allowed drop rate'),
        
        DeclareLaunchArgument('camera_topic', default_value='/sensors/cam_front/image_raw',
            description='Camera topic to subscribe'),
        DeclareLaunchArgument('lidar_topic', default_value='/sensors/lidar_main/points',
            description='Lidar topic to subscribe'),
        DeclareLaunchArgument('gps_topic', default_value='/sensors/gps_primary/fix',
            description='GPS topic to subscribe'),
        DeclareLaunchArgument('output_topic', default_value='/pipeline/main_perception_group/synced_bundle',
            description='Output synced bundle topic'),
        
        DeclareLaunchArgument('camera_id', default_value='cam_front',
            description='Camera sensor ID'),
        DeclareLaunchArgument('lidar_id', default_value='lidar_main',
            description='Lidar sensor ID'),
        DeclareLaunchArgument('gps_id', default_value='gps_primary',
            description='GPS sensor ID'),
        
        DeclareLaunchArgument('use_config_file', default_value='true',
            description='Use config file if true, otherwise use launch arguments'),
    ]
    
    return LaunchDescription(declared_arguments + [
        OpaqueFunction(function=launch_setup)
    ])


def launch_setup(context, *args, **kwargs):
    use_config_file = LaunchConfiguration('use_config_file').perform(context)
    config_file = LaunchConfiguration('config_file').perform(context)
    
    if use_config_file.lower() == 'true' and config_file and os.path.exists(config_file):
        node = create_node_from_yaml(config_file)
    else:
        node = create_node_from_args(context)
    
    return [node]


def create_node_from_yaml(config_file):
    with open(config_file, 'r') as f:
        config = yaml.safe_load(f)
    
    return Node(
        package='coordinator',
        executable='coordinator_node',
        name='coordinator_node',
        parameters=[config],
        output='screen'
    )


def create_node_from_args(context):
    sync_group_name = LaunchConfiguration('sync_group_name').perform(context)
    master_sensor = LaunchConfiguration('master_sensor').perform(context)
    sync_window_ms = LaunchConfiguration('sync_window_ms').perform(context)
    max_drop_rate = LaunchConfiguration('max_drop_rate').perform(context)
    
    camera_topic = LaunchConfiguration('camera_topic').perform(context)
    lidar_topic = LaunchConfiguration('lidar_topic').perform(context)
    gps_topic = LaunchConfiguration('gps_topic').perform(context)
    output_topic = LaunchConfiguration('output_topic').perform(context)
    
    camera_id = LaunchConfiguration('camera_id').perform(context)
    lidar_id = LaunchConfiguration('lidar_id').perform(context)
    gps_id = LaunchConfiguration('gps_id').perform(context)
    
    parameters = {
        'sync_group_name': sync_group_name,
        'master_sensor': master_sensor,
        'sync_sensors': [camera_id, lidar_id, gps_id],
        'sync_window_ms': int(sync_window_ms),
        'max_drop_rate': float(max_drop_rate),
        'camera_topic': camera_topic,
        'lidar_topic': lidar_topic,
        'gps_topic': gps_topic,
        'output_topic': output_topic,
        'camera_id': camera_id,
        'lidar_id': lidar_id,
        'gps_id': gps_id,
    }
    
    return Node(
        package='coordinator',
        executable='coordinator_node',
        name='coordinator_node',
        parameters=[parameters],
        output='screen'
    )
