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
    default_sensor_config = os.path.join(config_dir, 'sensor_manifest.yaml')

    declare_sensor_config_arg = DeclareLaunchArgument(
        'sensor_config',
        default_value=default_sensor_config,
        description='Path to sensor manifest configuration file (YAML format)'
    )

    def launch_setup(context, *args, **kwargs):
        config_path = LaunchConfiguration('sensor_config').perform(context)
        config = load_yaml_config(config_path)
        
        params = config.get('sensor_manifest', {}).get('ros__parameters', {})
        
        cameras = params.get('cameras', [])
        lidars = params.get('lidars', [])
        gps_list = params.get('gps', [])
        
        nodes = []
        
        for cam in cameras:
            cam_id = cam.get('id', f"camera_{len(nodes)}")
            cam_type = cam.get('type', 'usb_camera')
            
            cam_params = {
                'type': cam_type,
                'id': cam_id,
                'width': cam.get('width', 640),
                'height': cam.get('height', 480),
                'fps': cam.get('fps', 30),
                'frame_id': cam.get('frame_id', f'{cam_id}_frame'),
                'topic_name': cam.get('topic_name', f'/sensors/{cam_id}/image_raw'),
                'auto_reconnect': cam.get('auto_reconnect', True),
                'max_reconnect_attempts': cam.get('max_reconnect_attempts', 5),
                'reconnect_interval_ms': cam.get('reconnect_interval_ms', 1000),
                'max_consecutive_failures': cam.get('max_consecutive_failures', 3),
            }
            
            if cam_type == 'usb_camera':
                cam_params['device_id'] = cam.get('device_id', 0)
            elif cam_type == 'virtual_camera':
                cam_params['video_path'] = cam.get('video_path', '')
            
            cam_node = Node(
                package='sensor',
                executable='sensor_node',
                name=f'{cam_id}_node',
                parameters=[cam_params],
                output='screen'
            )
            nodes.append(cam_node)
        
        for lidar in lidars:
            lidar_id = lidar.get('id', f"lidar_{len(nodes)}")
            lidar_type = lidar.get('type', 'virtual_lidar')
            
            lidar_params = {
                'type': lidar_type,
                'id': lidar_id,
                'frame_id': lidar.get('frame_id', f'{lidar_id}_frame'),
                'topic_name': lidar.get('topic_name', f'/sensors/{lidar_id}/points'),
                'auto_reconnect': lidar.get('auto_reconnect', True),
                'max_reconnect_attempts': lidar.get('max_reconnect_attempts', 5),
                'reconnect_interval_ms': lidar.get('reconnect_interval_ms', 1000),
            }
            
            lidar_node = Node(
                package='sensor',
                executable='sensor_node',
                name=f'{lidar_id}_node',
                parameters=[lidar_params],
                output='screen'
            )
            nodes.append(lidar_node)
        
        for gps in gps_list:
            gps_id = gps.get('id', f"gps_{len(nodes)}")
            gps_type = gps.get('type', 'virtual_gps')
            
            gps_params = {
                'type': gps_type,
                'id': gps_id,
                'frame_id': gps.get('frame_id', f'{gps_id}_frame'),
                'topic_name': gps.get('topic_name', f'/sensors/{gps_id}/fix'),
                'auto_reconnect': gps.get('auto_reconnect', True),
                'max_reconnect_attempts': gps.get('max_reconnect_attempts', 5),
                'reconnect_interval_ms': gps.get('reconnect_interval_ms', 1000),
            }
            
            gps_node = Node(
                package='sensor',
                executable='sensor_node',
                name=f'{gps_id}_node',
                parameters=[gps_params],
                output='screen'
            )
            nodes.append(gps_node)
        
        return nodes

    ld = LaunchDescription()
    ld.add_action(declare_sensor_config_arg)
    ld.add_action(OpaqueFunction(function=launch_setup))
    return ld
