import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    pkg_render = get_package_share_directory('render')
    
    config_file = os.path.join(pkg_render, 'config', 'renderer.yaml')
    
    declare_config_file = DeclareLaunchArgument(
        'config_file',
        default_value=config_file,
        description='Path to renderer configuration file'
    )
    
    declare_image_topic = DeclareLaunchArgument(
        'image_topic',
        default_value='/sensors/cam_front/image_raw',
        description='Input image topic'
    )
    
    declare_inference_topic = DeclareLaunchArgument(
        'inference_topic',
        default_value='/perception/primary_object_detection/detections',
        description='Input inference result topic'
    )
    
    declare_gps_topic = DeclareLaunchArgument(
        'gps_topic',
        default_value='/sensors/gps_primary/fix',
        description='Input GPS topic'
    )
    
    declare_alert_topic = DeclareLaunchArgument(
        'alert_topic',
        default_value='/system/alerts',
        description='Input alert topic'
    )
    
    declare_output_topic = DeclareLaunchArgument(
        'output_topic',
        default_value='/visualization/rendered_image',
        description='Output rendered image topic'
    )
    
    declare_detection_enabled = DeclareLaunchArgument(
        'detection_enabled',
        default_value='true',
        description='Enable detection renderer'
    )
    
    declare_pose_enabled = DeclareLaunchArgument(
        'pose_enabled',
        default_value='true',
        description='Enable pose renderer'
    )
    
    declare_overlay_enabled = DeclareLaunchArgument(
        'overlay_enabled',
        default_value='true',
        description='Enable overlay renderer'
    )
    
    renderer_node = Node(
        package='render',
        executable='visualization_renderer_node',
        name='visualization_renderer_node',
        output='screen',
        parameters=[{
            'config_file': LaunchConfiguration('config_file'),
            'image_topic': LaunchConfiguration('image_topic'),
            'inference_topic': LaunchConfiguration('inference_topic'),
            'gps_topic': LaunchConfiguration('gps_topic'),
            'alert_topic': LaunchConfiguration('alert_topic'),
            'output_topic': LaunchConfiguration('output_topic'),
            'detection.enabled': LaunchConfiguration('detection_enabled'),
            'pose.enabled': LaunchConfiguration('pose_enabled'),
            'overlay.enabled': LaunchConfiguration('overlay_enabled'),
            'roi.enabled': True,
            'bounding_box.enabled': True,
            'bounding_box.line_width': 2,
            'label.enabled': True,
            'label.font_scale': 0.6,
            'label.show_confidence': True,
            'skeleton.enabled': True,
            'skeleton.line_width': 2,
            'timestamp.enabled': True,
            'fps.enabled': True,
            'gps.enabled': True,
            'alert_overlay.enabled': True,
            'statistics.enabled': True,
        }],
        remappings=[
            ('/system/renderer_status', '/system/renderer_status'),
        ]
    )
    
    return LaunchDescription([
        declare_config_file,
        declare_image_topic,
        declare_inference_topic,
        declare_gps_topic,
        declare_alert_topic,
        declare_output_topic,
        declare_detection_enabled,
        declare_pose_enabled,
        declare_overlay_enabled,
        renderer_node,
    ])
