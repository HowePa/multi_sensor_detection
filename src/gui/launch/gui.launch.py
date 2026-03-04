from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
import os
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    pkg_share = get_package_share_directory('gui')
    config_dir = os.path.join(pkg_share, 'config')
    gui_config = os.path.join(config_dir, 'gui_config.yaml')

    declare_config_arg = DeclareLaunchArgument(
        'config',
        default_value=gui_config,
        description='Path to GUI configuration file'
    )

    gui_node = Node(
        package='gui',
        executable='gui_node',
        name='gui_node',
        output='screen',
        parameters=[
            {'config_file': LaunchConfiguration('config')}
        ]
    )

    ld = LaunchDescription()

    ld.add_action(declare_config_arg)
    ld.add_action(gui_node)

    return ld
