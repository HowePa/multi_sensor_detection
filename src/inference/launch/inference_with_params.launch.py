from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument, GroupAction
from launch.substitutions import LaunchConfiguration
import os
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    pkg_share = get_package_share_directory('inference')
    
    return LaunchDescription([
        DeclareLaunchArgument('config_file', 
            default_value=os.path.join(pkg_share, 'config', 'inference_config.yaml')),
        DeclareLaunchArgument('node_name', default_value='inference_node'),
        DeclareLaunchArgument('use_sim_time', default_value='false'),
        
        GroupAction([
            Node(
                package='inference',
                executable='inference_main',
                name=LaunchConfiguration('node_name'),
                parameters=[
                    LaunchConfiguration('config_file'),
                    {'use_sim_time': LaunchConfiguration('use_sim_time')}
                ],
                output='screen',
                emulate_tty=True,
            )
        ])
    ])
