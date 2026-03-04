from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument, OpaqueFunction
from launch.substitutions import LaunchConfiguration
import os
import sys
from ament_index_python.packages import get_package_share_directory

sys.path.insert(0, os.path.dirname(__file__))
from config_loader import load_yaml_config


def generate_launch_description():
    pkg_share = get_package_share_directory('startup')
    config_dir = os.path.join(pkg_share, 'config')
    default_alert_config = os.path.join(config_dir, 'alert_rules.yaml')
    default_audit_config = os.path.join(config_dir, 'audit_config.yaml')

    declare_alert_config_arg = DeclareLaunchArgument(
        'alert_config',
        default_value=default_alert_config,
        description='Path to alert rules configuration file (YAML format)'
    )

    declare_audit_config_arg = DeclareLaunchArgument(
        'audit_config',
        default_value=default_audit_config,
        description='Path to audit logger configuration file (YAML format)'
    )

    def launch_setup(context, *args, **kwargs):
        alert_config_path = LaunchConfiguration('alert_config').perform(context)
        audit_config_path = LaunchConfiguration('audit_config').perform(context)
        
        audit_config = load_yaml_config(audit_config_path)
        
        # alert 节点使用 config_file 参数指定配置文件路径
        alert_params = {
            'config_file': alert_config_path,
            'enable_alert': True,
            'anti_shake_window_ms': 500,
            'suppress_repeat_alert': True,
            'repeat_alert_interval_s': 60,
            'publish_roi_markers': True
        }
        
        # 提取审计配置，展平处理
        audit_params_raw = audit_config.get('audit_logger', {}).get('ros__parameters', {})
        
        # 手动处理审计配置的展平
        audit_params = {}
        for k, v in audit_params_raw.items():
            if isinstance(v, dict):
                for sub_k, sub_v in v.items():
                    audit_params[f'{k}.{sub_k}'] = sub_v
            else:
                audit_params[k] = v

        alert_engine_node = Node(
            package='alert',
            executable='alert_rule_engine_node',
            name='alert_rule_engine_node',
            parameters=[alert_params],
            output='screen'
        )

        audit_logger_node = Node(
            package='logger',
            executable='audit_logger_node',
            name='audit_logger_node',
            parameters=[audit_params],
            output='screen'
        )

        return [alert_engine_node, audit_logger_node]

    ld = LaunchDescription()
    ld.add_action(declare_alert_config_arg)
    ld.add_action(declare_audit_config_arg)
    ld.add_action(OpaqueFunction(function=launch_setup))
    return ld
