from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
import os
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    pkg_share = get_package_share_directory('startup')
    config_dir = os.path.join(pkg_share, 'config')
    pipeline_config = os.path.join(config_dir, 'pipeline_manifest.yaml')

    declare_pipeline_config_arg = DeclareLaunchArgument(
        'pipeline_config',
        default_value=pipeline_config,
        description='Path to pipeline manifest configuration file'
    )

    coordinator_node = Node(
        package='coordinator',
        executable='coordinator_node',
        name='coordinator_node',
        parameters=[
            {'sync_group_name': 'main_perception_group'},
            {'master_sensor': 'cam_front'},
            {'sync_sensors': ['cam_front', 'lidar_main', 'gps_primary']},
            {'sync_window_ms': 50},
            {'max_drop_rate': 0.1},
            {'camera_topic': '/sensors/cam_front/image_raw'},
            {'lidar_topic': '/sensors/lidar_main/points'},
            {'gps_topic': '/sensors/gps_primary/fix'},
            {'output_topic': '/pipeline/main_perception_group/synced_bundle'},
            {'camera_id': 'cam_front'},
            {'lidar_id': 'lidar_main'},
            {'gps_id': 'gps_primary'}
        ],
        output='screen'
    )

    perception_node = Node(
        package='inference',
        executable='inference_main',
        name='inference_node',
        parameters=[
            {'task_name': 'primary_object_detection'},
            {'input_topic': '/pipeline/main_perception_group/synced_bundle'},
            {'input_camera_id': 'cam_front'},
            {'output_detections_topic': '/perception/primary_object_detection/detections'},
            {'output_debug_topic': '/perception/primary_object_detection/debug_image'},
            {'enable_debug_output': False},
            {'model.type': 'yolov8_det'},
            {'model.model_path': '/opt/system/models/yolov11s.engine'},
            {'model.device': 'GPU'},
            {'model.confidence_threshold': 0.5}
        ],
        output='screen'
    )

    visualization_node = Node(
        package='render',
        executable='visualization_renderer_node',
        name='visualization_renderer_node',
        parameters=[
            {'layout': 'dual_view'},
            {'output_topic_prefix': '/visualization'},
            {'render_config.bounding_box.enabled': True},
            {'render_config.bounding_box.line_width': 2},
            {'render_config.label.enabled': True},
            {'render_config.label.font_size': 12},
            {'render_config.label.show_confidence': True},
            {'render_config.alert_overlay.enabled': True},
            {'render_config.alert_overlay.show_level': 1},
            {'render_config.gps_overlay.enabled': True}
        ],
        output='screen'
    )

    ld = LaunchDescription()

    ld.add_action(declare_pipeline_config_arg)

    ld.add_action(coordinator_node)
    ld.add_action(perception_node)
    ld.add_action(visualization_node)

    return ld
