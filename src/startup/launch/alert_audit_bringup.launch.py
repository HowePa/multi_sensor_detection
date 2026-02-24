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
    alert_config = os.path.join(config_dir, 'alert_rules.yaml')
    audit_config = os.path.join(config_dir, 'audit_config.yaml')

    # Declare launch arguments
    declare_alert_config_arg = DeclareLaunchArgument(
        'alert_config',
        default_value=alert_config,
        description='Path to alert rules configuration file'
    )

    declare_audit_config_arg = DeclareLaunchArgument(
        'audit_config',
        default_value=audit_config,
        description='Path to audit logger configuration file'
    )

    # Alert rule engine node
    alert_engine_node = Node(
        package='alert',
        executable='alert_rule_engine_node',
        name='alert_rule_engine_node',
        parameters=[
            {'global.enable_alert': True},
            {'global.anti_shake_window_ms': 500},
            {'global.suppress_repeat_alert': True},
            {'global.repeat_alert_interval_s': 60}
        ],
        output='screen'
    )

    # Audit logger node
    audit_logger_node = Node(
        package='logger',
        executable='audit_logger_node',
        name='audit_logger_node',
        parameters=[
            {'storage.type': 'sqlite'},
            {'storage.database_path': '/opt/system/data/audit/audit_log.db'},
            {'storage.evidence_root_path': '/opt/system/data/audit/evidence/'},
            {'storage.evidence_image_format': 'jpg'},
            {'storage.evidence_image_quality': 85},
            {'rotation.enable_auto_rotation': True},
            {'rotation.max_retention_days': 30},
            {'rotation.max_storage_size_mb': 10240},
            {'rotation.rotation_check_interval_s': 3600},
            {'security.enable_hash_check': True},
            {'security.hash_algorithm': 'sha256'},
            {'security.read_only_after_write': True},
            {'level_config.min_storage_level': 1},
            {'level_config.min_evidence_level': 2}
        ],
        output='screen'
    )

    # Create launch description
    ld = LaunchDescription()

    # Add launch arguments
    ld.add_action(declare_alert_config_arg)
    ld.add_action(declare_audit_config_arg)

    # Add nodes
    ld.add_action(alert_engine_node)
    ld.add_action(audit_logger_node)

    return ld
