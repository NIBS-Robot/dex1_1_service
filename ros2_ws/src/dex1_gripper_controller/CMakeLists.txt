cmake_minimum_required(VERSION 3.16)
project(dex1_gripper_controller)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)

# 本包位于 <dex1_1_service>/ros2_ws/src/dex1_gripper_controller，
# 复用仓库内 include/ 下的 vendor 头文件与 lib/ 下的预编译电机 SDK。
set(DEX1_SERVICE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../.." CACHE PATH
    "Path to the dex1_1_service repository root")

if(NOT EXISTS "${DEX1_SERVICE_ROOT}/include/unitreeMotor/unitreeMotor.h")
  message(FATAL_ERROR "dex1_1_service 仓库根目录不正确: ${DEX1_SERVICE_ROOT}")
endif()

if(CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "aarch64")
  set(DEX1_MOTOR_SDK "${DEX1_SERVICE_ROOT}/lib/libUnitreeMotorSDK_Arm64.so")
else()
  set(DEX1_MOTOR_SDK "${DEX1_SERVICE_ROOT}/lib/libUnitreeMotorSDK_Linux64.so")
endif()

if(NOT EXISTS "${DEX1_MOTOR_SDK}")
  message(FATAL_ERROR "找不到预编译电机 SDK: ${DEX1_MOTOR_SDK}")
endif()

add_library(dex1_gripper_motor STATIC src/gripper_motor.cpp)
set_target_properties(dex1_gripper_motor PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(dex1_gripper_motor
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_include_directories(dex1_gripper_motor
  SYSTEM PUBLIC
    "${DEX1_SERVICE_ROOT}/include"
)
target_link_libraries(dex1_gripper_motor PUBLIC "${DEX1_MOTOR_SDK}")
target_compile_options(dex1_gripper_motor PRIVATE -Wall -Wextra)

add_executable(dex1_gripper_controller_node src/dex1_gripper_controller_node.cpp)
# 显式固定 RPATH：只指向仓库 lib/ 下的预编译电机 SDK，避免构建时环境
# （例如 conda 的 /home/ubuntu/miniconda3/lib）被自动带进 RUNPATH 而劫持
# libstdc++/libgcc 等系统库。ROS 自身的库按惯例由 setup.bash 提供。
set_target_properties(dex1_gripper_controller_node PROPERTIES
  OUTPUT_NAME dex1_gripper_controller
  BUILD_RPATH "${DEX1_SERVICE_ROOT}/lib"
  INSTALL_RPATH "${DEX1_SERVICE_ROOT}/lib"
  BUILD_WITH_INSTALL_RPATH TRUE
)
target_compile_options(dex1_gripper_controller_node PRIVATE -Wall -Wextra)
target_link_libraries(dex1_gripper_controller_node dex1_gripper_motor)
ament_target_dependencies(dex1_gripper_controller_node rclcpp std_msgs)

install(TARGETS dex1_gripper_controller_node
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)
install(DIRECTORY launch config
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
