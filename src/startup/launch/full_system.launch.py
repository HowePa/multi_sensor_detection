from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
import os
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    # Get package share directory
    pkg_share = get_package_share_directory('startup')
    launch_dir = os.path.join(pkg_share, 'launch')

    # Include sensor bringup launch file
    sensor_bringup = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(launch_dir, 'sensor_bringup.launch.py'))
    )

    # Include pipeline bringup launch file
    pipeline_bringup = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(launch_dir, 'pipeline_bringup.launch.py'))
    )

    # Include alert and audit bringup launch file
    alert_audit_bringup = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(launch_dir, 'alert_audit_bringup.launch.py'))
    )

    # Create launch description
    ld = LaunchDescription()

    # Add included launch files
    ld.add_action(sensor_bringup)
    ld.add_action(pipeline_bringup)
    ld.add_action(alert_audit_bringup)

    return ld
