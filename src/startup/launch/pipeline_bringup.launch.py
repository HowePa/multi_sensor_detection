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
    default_pipeline_config = os.path.join(config_dir, 'pipeline_manifest.yaml')

    declare_pipeline_config_arg = DeclareLaunchArgument(
        'pipeline_config',
        default_value=default_pipeline_config,
        description='Path to pipeline manifest configuration file (YAML format)'
    )

    def launch_setup(context, *args, **kwargs):
        config_path = LaunchConfiguration('pipeline_config').perform(context)
        config = load_yaml_config(config_path)
        
        params = config.get('pipeline', {}).get('ros__parameters', {})
        
        sync_groups = params.get('sync_groups', [])
        inference_tasks = params.get('inference_tasks', [])
        visualization = params.get('visualization', {})
        
        # 同步组参数
        coordinator_params = {}
        if sync_groups:
            sync_group = sync_groups[0]
            coordinator_params = {
                'sync_group_name': sync_group.get('name', 'main_perception_group'),
                'master_sensor': sync_group.get('master_sensor', 'cam_front'),
                'sync_sensors': sync_group.get('sync_sensors', []),
                'sync_window_ms': sync_group.get('sync_window_ms', 50),
                'max_drop_rate': sync_group.get('max_drop_rate', 0.1),
                'output_topic': sync_group.get('output_topic', '/pipeline/main_perception_group/synced_bundle'),
            }
        
        # 推理任务参数
        inference_params = {}
        if inference_tasks:
            task_names = []
            for task in inference_tasks:
                if task.get('enabled', True):
                    task_names.append(task.get('name', 'unknown_task'))
            
            inference_params['tasks'] = task_names
            inference_params['input_topic'] = inference_tasks[0].get('input_topic', '/pipeline/main_perception_group/synced_bundle')
            
            for task in inference_tasks:
                if not task.get('enabled', True):
                    continue
                    
                task_name = task.get('name', 'unknown_task')
                model = task.get('model', {})
                prefix = f'tasks.{task_name}'
                
                inference_params[f'{prefix}.input_camera_id'] = task.get('input_camera_id', 'cam_front')
                inference_params[f'{prefix}.output_detections_topic'] = task.get('output_detections_topic', f'/perception/{task_name}/detections')
                inference_params[f'{prefix}.output_debug_topic'] = task.get('output_debug_topic', f'/perception/{task_name}/debug_image')
                inference_params[f'{prefix}.enable_debug_output'] = task.get('enable_debug_output', False)
                inference_params[f'{prefix}.enabled'] = task.get('enabled', True)
                
                inference_params[f'{prefix}.model.type'] = model.get('type', 'yolov8_det')
                inference_params[f'{prefix}.model.model_path'] = model.get('model_path', '/opt/system/models/yolov11s.engine')
                inference_params[f'{prefix}.model.device'] = model.get('device', 'GPU')
                inference_params[f'{prefix}.model.confidence_threshold'] = model.get('confidence_threshold', 0.5)
                inference_params[f'{prefix}.model.iou_threshold'] = model.get('iou_threshold', 0.4)
                inference_params[f'{prefix}.model.input_width'] = model.get('input_width', 640)
                inference_params[f'{prefix}.model.input_height'] = model.get('input_height', 640)
                inference_params[f'{prefix}.model.class_names'] = model.get('class_names', [])
        
        # 渲染参数
        render_params = {}
        if visualization:
            render_config = visualization.get('render_config', {})
            render_channels = visualization.get('render_channels', [])
            detection = render_config.get('detection', {})
            pose = render_config.get('pose', {})
            overlay = render_config.get('overlay', {})
            
            render_params['gps_topic'] = visualization.get('gps_topic', '/sensors/gps_virtual/fix')
            render_params['alert_topic'] = visualization.get('alert_topic', '/system/alerts')
            
            # 渲染通道配置
            if render_channels:
                channel_ids = []
                for channel in render_channels:
                    if channel.get('enabled', True):
                        channel_ids.append(channel.get('camera_id', 'unknown'))
                
                render_params['channels'] = channel_ids
                
                for channel in render_channels:
                    if not channel.get('enabled', True):
                        continue
                    
                    camera_id = channel.get('camera_id', 'unknown')
                    prefix = f'channels.{camera_id}'
                    
                    render_params[f'{prefix}.image_topic'] = channel.get('image_topic', f'/sensors/{camera_id}/image_raw')
                    render_params[f'{prefix}.inference_topic'] = channel.get('inference_topic', f'/perception/{camera_id}/detections')
                    render_params[f'{prefix}.output_topic'] = channel.get('output_topic', f'/visualization/{camera_id}/rendered')
                    render_params[f'{prefix}.enabled'] = True
            
            # 检测框渲染配置
            render_params['detection.enabled'] = detection.get('enabled', True)
            render_params['bounding_box.enabled'] = detection.get('bounding_box', {}).get('enabled', True)
            render_params['bounding_box.line_width'] = detection.get('bounding_box', {}).get('line_width', 2)
            render_params['label.enabled'] = detection.get('label', {}).get('enabled', True)
            render_params['label.font_scale'] = detection.get('label', {}).get('font_scale', 0.6)
            render_params['label.show_confidence'] = detection.get('label', {}).get('show_confidence', True)
            
            # 姿态估计渲染配置
            render_params['pose.enabled'] = pose.get('enabled', True)
            render_params['skeleton.enabled'] = pose.get('skeleton', {}).get('enabled', True)
            render_params['skeleton.line_width'] = pose.get('skeleton', {}).get('line_width', 2)
            
            # 叠加信息渲染配置
            render_params['overlay.enabled'] = overlay.get('enabled', True)
            render_params['timestamp.enabled'] = overlay.get('timestamp', {}).get('enabled', True)
            render_params['fps.enabled'] = overlay.get('fps', {}).get('enabled', True)
            render_params['gps.enabled'] = overlay.get('gps', {}).get('enabled', True)
            render_params['alert_overlay.enabled'] = overlay.get('alert_overlay', {}).get('enabled', True)
            render_params['statistics.enabled'] = overlay.get('statistics', {}).get('enabled', True)
        
        # 创建节点
        coordinator_node = Node(
            package='coordinator',
            executable='coordinator_node',
            name='coordinator_node',
            parameters=[coordinator_params],
            output='screen'
        )

        inference_node = Node(
            package='inference',
            executable='inference_main',
            name='inference_node',
            parameters=[inference_params],
            output='screen'
        )

        visualization_node = Node(
            package='render',
            executable='visualization_renderer_node',
            name='visualization_renderer_node',
            parameters=[render_params],
            output='screen'
        )

        return [coordinator_node, inference_node, visualization_node]

    ld = LaunchDescription()
    ld.add_action(declare_pipeline_config_arg)
    ld.add_action(OpaqueFunction(function=launch_setup))
    return ld
