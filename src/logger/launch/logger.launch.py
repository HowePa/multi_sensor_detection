import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    pkg_logger = get_package_share_directory('logger')
    
    config_file = os.path.join(pkg_logger, 'config', 'logger.yaml')
    
    declare_config_file = DeclareLaunchArgument(
        'config_file',
        default_value=config_file,
        description='Path to logger configuration file'
    )
    
    declare_database_path = DeclareLaunchArgument(
        'database_path',
        default_value='/opt/system/data/audit/audit_log.db',
        description='Path to SQLite database file'
    )
    
    declare_evidence_path = DeclareLaunchArgument(
        'evidence_path',
        default_value='/opt/system/data/audit/evidence/',
        description='Path to evidence storage directory'
    )
    
    declare_max_retention_days = DeclareLaunchArgument(
        'max_retention_days',
        default_value='30',
        description='Maximum retention days for logs'
    )
    
    declare_max_storage_mb = DeclareLaunchArgument(
        'max_storage_size_mb',
        default_value='10240',
        description='Maximum storage size in MB'
    )
    
    declare_enable_rotation = DeclareLaunchArgument(
        'enable_auto_rotation',
        default_value='true',
        description='Enable automatic log rotation'
    )
    
    declare_image_sources = DeclareLaunchArgument(
        'image_sources',
        default_value='["/sensors/cam_front/image_raw"]',
        description='List of image topic sources for evidence capture'
    )
    
    logger_node = Node(
        package='logger',
        executable='audit_logger_node',
        name='audit_logger_node',
        output='screen',
        parameters=[{
            'storage.database_path': LaunchConfiguration('database_path'),
            'storage.evidence_root_path': LaunchConfiguration('evidence_path'),
            'storage.image_format': 'jpg',
            'storage.image_quality': 85,
            'storage.read_only_after_write': True,
            'storage.enable_hash_check': True,
            'rotation.enable_auto_rotation': LaunchConfiguration('enable_auto_rotation'),
            'rotation.max_retention_days': LaunchConfiguration('max_retention_days'),
            'rotation.max_storage_size_mb': LaunchConfiguration('max_storage_size_mb'),
            'rotation.rotation_check_interval_s': 3600,
            'level_config.min_storage_level': 1,
            'level_config.min_evidence_level': 2,
            'image_sources': ['sensors/cam_front/image_raw'],
        }],
        remappings=[
            ('/system/alerts', '/system/alerts'),
            ('/system/alerts_array', '/system/alerts_array'),
            ('/system/audit_status', '/system/audit_status'),
        ]
    )
    
    return LaunchDescription([
        declare_config_file,
        declare_database_path,
        declare_evidence_path,
        declare_max_retention_days,
        declare_max_storage_mb,
        declare_enable_rotation,
        declare_image_sources,
        logger_node,
    ])
