from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument, OpaqueFunction
from launch.substitutions import LaunchConfiguration
import os
import yaml
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    pkg_share = get_package_share_directory('inference')
    default_config = os.path.join(pkg_share, 'config', 'inference_config.yaml')
    
    declared_arguments = [
        DeclareLaunchArgument('config_file', default_value=default_config,
            description='YAML configuration file path for inference node'),
        
        DeclareLaunchArgument('task_name', default_value='primary_object_detection',
            description='Inference task name'),
        DeclareLaunchArgument('input_topic', default_value='/pipeline/main_perception_group/synced_bundle',
            description='Input synced bundle topic'),
        DeclareLaunchArgument('input_camera_id', default_value='cam_front',
            description='Camera ID to extract from bundle'),
        DeclareLaunchArgument('output_detections_topic', default_value='/perception/primary_object_detection/detections',
            description='Output detections topic'),
        DeclareLaunchArgument('output_debug_topic', default_value='/perception/primary_object_detection/debug_image',
            description='Output debug image topic'),
        DeclareLaunchArgument('enable_debug_output', default_value='false',
            description='Enable debug image output'),
        
        DeclareLaunchArgument('model_type', default_value='yolov8_det',
            description='Model type: yolov8_det, yolov26m_pose, yolov11, etc.'),
        DeclareLaunchArgument('model_path', default_value='/opt/system/models/yolov11s.engine',
            description='Model file path'),
        DeclareLaunchArgument('device', default_value='GPU',
            description='Inference device: CPU, GPU, TensorRT'),
        DeclareLaunchArgument('confidence_threshold', default_value='0.5',
            description='Detection confidence threshold'),
        
        DeclareLaunchArgument('use_config_file', default_value='true',
            description='Use config file if true, otherwise use launch arguments'),
        
        DeclareLaunchArgument('node_name', default_value='inference_node',
            description='Node name'),
    ]
    
    return LaunchDescription(declared_arguments + [
        OpaqueFunction(function=launch_setup)
    ])


def launch_setup(context, *args, **kwargs):
    use_config_file = LaunchConfiguration('use_config_file').perform(context)
    config_file = LaunchConfiguration('config_file').perform(context)
    
    if use_config_file.lower() == 'true' and config_file and os.path.exists(config_file):
        node = create_node_from_yaml(context, config_file)
    else:
        node = create_node_from_args(context)
    
    return [node]


def create_node_from_yaml(context, config_file):
    node_name = LaunchConfiguration('node_name').perform(context)
    
    with open(config_file, 'r') as f:
        config = yaml.safe_load(f)
    
    return Node(
        package='inference',
        executable='inference_main',
        name=node_name,
        parameters=[config],
        output='screen',
        emulate_tty=True,
    )


def create_node_from_args(context):
    node_name = LaunchConfiguration('node_name').perform(context)
    task_name = LaunchConfiguration('task_name').perform(context)
    input_topic = LaunchConfiguration('input_topic').perform(context)
    input_camera_id = LaunchConfiguration('input_camera_id').perform(context)
    output_detections_topic = LaunchConfiguration('output_detections_topic').perform(context)
    output_debug_topic = LaunchConfiguration('output_debug_topic').perform(context)
    enable_debug_output = LaunchConfiguration('enable_debug_output').perform(context)
    
    model_type = LaunchConfiguration('model_type').perform(context)
    model_path = LaunchConfiguration('model_path').perform(context)
    device = LaunchConfiguration('device').perform(context)
    confidence_threshold = LaunchConfiguration('confidence_threshold').perform(context)
    
    parameters = {
        'task_name': task_name,
        'input_topic': input_topic,
        'input_camera_id': input_camera_id,
        'output_detections_topic': output_detections_topic,
        'output_debug_topic': output_debug_topic,
        'enable_debug_output': enable_debug_output.lower() == 'true',
        'model.type': model_type,
        'model.model_path': model_path,
        'model.device': device,
        'model.confidence_threshold': float(confidence_threshold),
    }
    
    return Node(
        package='inference',
        executable='inference_main',
        name=node_name,
        parameters=[parameters],
        output='screen',
        emulate_tty=True,
    )
