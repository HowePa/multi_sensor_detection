import yaml
import os


def load_yaml_config(config_path):
    """
    加载YAML配置文件并返回配置字典
    
    Args:
        config_path: YAML配置文件的绝对路径
        
    Returns:
        dict: 解析后的配置字典
        
    Raises:
        FileNotFoundError: 配置文件不存在
        yaml.YAMLError: YAML格式错误
    """
    if not os.path.exists(config_path):
        raise FileNotFoundError(f"Config file not found: {config_path}")
    
    with open(config_path, 'r', encoding='utf-8') as f:
        config = yaml.safe_load(f)
    
    if config is None:
        config = {}
    
    return config


def flatten_config(config, parent_key='', sep='.'):
    """
    将嵌套字典展平为ROS2参数格式
    
    例如:
        {'a': {'b': 1, 'c': 2}} -> {'a.b': 1, 'a.c': 2}
        
    Args:
        config: 嵌套的配置字典
        parent_key: 父级键名
        sep: 分隔符，默认为'.'
        
    Returns:
        dict: 展平后的参数字典
    """
    items = []
    for k, v in config.items():
        new_key = f"{parent_key}{sep}{k}" if parent_key else k
        if isinstance(v, dict):
            items.extend(flatten_config(v, new_key, sep=sep).items())
        elif isinstance(v, list):
            items.append((new_key, v))
        else:
            items.append((new_key, v))
    return dict(items)


def extract_node_params(config, root_key):
    """
    从配置中提取ros__parameters部分并展平为ROS2节点参数
    
    Args:
        config: 完整的配置字典
        root_key: 根键名（如'sensor_manifest', 'pipeline'等）
        
    Returns:
        dict: 展平后的节点参数字典
        
    Raises:
        KeyError: 根键不存在于配置中
    """
    if root_key not in config:
        raise KeyError(f"Root key '{root_key}' not found in config. Available keys: {list(config.keys())}")
    
    node_config = config[root_key]
    
    if 'ros__parameters' in node_config:
        params = node_config['ros__parameters']
    else:
        params = node_config
    
    return flatten_config(params)


def get_nested_value(config, keys, default=None):
    """
    安全地获取嵌套字典中的值
    
    Args:
        config: 配置字典
        keys: 键的列表，如 ['level1', 'level2', 'level3']
        default: 默认值
        
    Returns:
        找到的值或默认值
    """
    current = config
    for key in keys:
        if isinstance(current, dict) and key in current:
            current = current[key]
        else:
            return default
    return current
