#!/usr/bin/python3

from ament_index_python.packages import get_package_share_directory

from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch.actions import LogInfo

import os

def generate_launch_description():
    share_dir = get_package_share_directory('yhs_can_control')
    parameter_file = LaunchConfiguration('params_file')
    command_source = LaunchConfiguration('command_source')
#    node_name = 'yhs_can_control_node'

    params_declare = DeclareLaunchArgument('params_file',
                                           default_value=os.path.join(
                                               share_dir, 'params', 'cfg.yaml'),
                                           description='FPath to the ROS2 parameters file to use.')

    command_source_declare = DeclareLaunchArgument(
        'command_source', default_value='cmd_vel',
        description='Motion input: ctrl_cmd or cmd_vel')

    yhs_can_control_node = Node(package='yhs_can_control',
                                executable='yhs_can_control_node',
                                name='yhs_can_control_node',
                                output='screen',
                                parameters=[parameter_file, {'command_source': command_source}]
                                )

    return LaunchDescription([
        params_declare,
        command_source_declare,
        yhs_can_control_node
    ])

