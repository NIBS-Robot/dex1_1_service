# Copyright (c) 2025, Unitree Robotics Co., Ltd. All rights reserved.

import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    config = os.path.join(
        get_package_share_directory('dex1_gripper_controller'),
        'config',
        'dex1_gripper_controller.yaml',
    )

    return LaunchDescription([
        Node(
            package='dex1_gripper_controller',
            executable='dex1_gripper_controller',
            name='dex1_gripper_controller',
            output='screen',
            parameters=[config],
        ),
    ])
