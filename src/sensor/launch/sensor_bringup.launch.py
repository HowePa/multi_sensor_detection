from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, OpaqueFunction
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
import os
import yaml
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    declared_arguments = [
        DeclareLaunchArgument('config_file', default_value='',
            description='YAML configuration file path for multi-sensor mode'),
        
        DeclareLaunchArgument('sensor_type', default_value='',
            description='Sensor type: usb_camera, virtual_camera, virtual_lidar, virtual_gps'),
        DeclareLaunchArgument('sensor_id', default_value='',
            description='Sensor ID'),
        DeclareLaunchArgument('device_id', default_value='0',
            description='Device ID for USB camera'),
        DeclareLaunchArgument('video_path', default_value='',
            description='Video file path for virtual camera'),
        DeclareLaunchArgument('frame_id', default_value='',
            description='Frame ID'),
        DeclareLaunchArgument('topic_name', default_value='',
            description='Topic name'),
        
        DeclareLaunchArgument('width', default_value='640',
            description='Image width'),
        DeclareLaunchArgument('height', default_value='480',
            description='Image height'),
        DeclareLaunchArgument('fps', default_value='30',
            description='Frame rate'),
        
        DeclareLaunchArgument('auto_reconnect', default_value='true',
            description='Enable auto reconnect'),
        DeclareLaunchArgument('max_reconnect_attempts', default_value='5',
            description='Max reconnect attempts'),
        DeclareLaunchArgument('reconnect_interval_ms', default_value='1000',
            description='Reconnect interval in milliseconds'),
    ]
    
    return LaunchDescription(declared_arguments + [
        OpaqueFunction(function=launch_setup)
    ])


def launch_setup(context, *args, **kwargs):
    config_file = LaunchConfiguration('config_file').perform(context)
    nodes = []
    
    if config_file and os.path.exists(config_file):
        nodes = create_nodes_from_yaml(config_file)
    else:
        node = create_node_from_args(context)
        if node:
            nodes.append(node)
    
    return nodes


def create_nodes_from_yaml(config_file):
    nodes = []
    
    with open(config_file, 'r') as f:
        config = yaml.safe_load(f)
    
    sensors = config.get('sensors', [])
    
    for sensor_cfg in sensors:
        sensor_type = sensor_cfg.get('type', '')
        sensor_id = sensor_cfg.get('id', '')
        
        node = Node(
            package='sensor',
            executable='sensor_node',
            name=f'{sensor_type}_{sensor_id}',
            parameters=[sensor_cfg],
            output='screen'
        )
        nodes.append(node)
    
    return nodes


def create_node_from_args(context):
    sensor_type = LaunchConfiguration('sensor_type').perform(context)
    
    if not sensor_type:
        return None
    
    sensor_id = LaunchConfiguration('sensor_id').perform(context)
    device_id = LaunchConfiguration('device_id').perform(context)
    video_path = LaunchConfiguration('video_path').perform(context)
    frame_id = LaunchConfiguration('frame_id').perform(context)
    topic_name = LaunchConfiguration('topic_name').perform(context)
    width = LaunchConfiguration('width').perform(context)
    height = LaunchConfiguration('height').perform(context)
    fps = LaunchConfiguration('fps').perform(context)
    auto_reconnect = LaunchConfiguration('auto_reconnect').perform(context)
    max_reconnect_attempts = LaunchConfiguration('max_reconnect_attempts').perform(context)
    reconnect_interval_ms = LaunchConfiguration('reconnect_interval_ms').perform(context)
    
    parameters = {
        'type': sensor_type,
        'id': sensor_id or f'{sensor_type}_0',
        'device_id': int(device_id),
        'video_path': video_path,
        'frame_id': frame_id or f'{sensor_type}_frame',
        'topic_name': topic_name,
        'width': int(width),
        'height': int(height),
        'fps': int(fps),
        'auto_reconnect': auto_reconnect.lower() == 'true',
        'max_reconnect_attempts': int(max_reconnect_attempts),
        'reconnect_interval_ms': int(reconnect_interval_ms),
    }
    
    return Node(
        package='sensor',
        executable='sensor_node',
        name=f'{sensor_type}_{sensor_id}' if sensor_id else sensor_type,
        parameters=[parameters],
        output='screen'
    )
