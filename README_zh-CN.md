<div align="center">
  <h1 align="center">
    <a href="https://www.unitree.com/cn/Dex1-1" target="_blank">Dex1_1 Service</a>
  </h1>
  <a href="https://www.unitree.com/" target="_blank">
    <img src="https://www.unitree.com/images/0079f8938336436e955ea3a98c4e1e59.svg" alt="Unitree LOGO" width="15%">
  </a>
  <p align="center">
    <a> English </a> | <a href="README_zh-CN.md">中文</a> </a>
  </p>
</div>

# 0. 📖 介绍

这是一个用于 Dex1_1 夹爪的 serial2dds 服务。

Dex1_1 是 Unitree 开发的夹爪，为具⾝智能应⽤⽽⽣。

<p align="center">
  <a href="https://oss-global-cdn.unitree.com/static/3077509a2c6e4a9ebe1e57d45a42d1af_1796x1420.png">
    <img src="https://oss-global-cdn.unitree.com/static/3077509a2c6e4a9ebe1e57d45a42d1af_1796x1420.png" alt="dex1-1 gripper" style="width: 45%;">
  </a>
</p>

```mermaid
graph LR
A(user) -- rt/dex1/right/cmd --> B(dex1_1, motor_id = 0)
B(dex1_1, motor_id = 0) -- rt/dex1/right/state --> A(user)

C(user) -- rt/dex1/left/cmd --> D(dex1_1, motor_id = 1)
D(dex1_1, motor_id = 1) -- rt/dex1/left/state --> C(user)
```

# 1. 📦 安装

```bash
# 在用户开发计算单元 PC2（NVIDIA Jetson Orin NX 板）
sudo apt update
sudo apt install libserialport-dev
sudo apt install libspdlog-dev libboost-all-dev libyaml-cpp-dev libfmt-dev
cd ~
git clone https://github.com/unitreerobotics/dex1_1_service
cd dex1_1_service
mkdir build && cd build
cmake ..
make -j6
```

> 💡 注意：在 `lib` 目录下提供了上述安装命令中 sudo apt install libserialport-dev 的离线 deb 文件（Ubuntu 22.04），同时提供 `arm64`（Jetson）和 `amd64`（x86_64）两种架构，以供用户方便离线安装。如果你在安装 libserialport 时遇到问题，可以尝试安装这两个 deb 文件。要注意安装顺序，以下是安装命令示例：
> ```bash
> # arm64（NVIDIA Jetson Orin NX）
> sudo dpkg -i lib/libserialport0_0.1.1-3_arm64.deb
> sudo dpkg -i lib/libserialport-dev_0.1.1-3_arm64.deb
>
> # amd64 / x86_64 PC
> sudo dpkg -i lib/libserialport0_0.1.1-3_amd64.deb
> sudo dpkg -i lib/libserialport-dev_0.1.1-3_amd64.deb
> ```

# 2. 🚀 启动

```bash
# 运行 `sudo ./dex1_1_gripper_server -h` 查看帮助详情。输出为：
# Unitree Dex1-1 Gripper Server:
#   -h [ --help ]                produce help message
#   -v [ --version ]             show version
#   -n [ --network ] arg (=eth0) dds networkInterface
#   -c [ --calibration ]         calibrate the gripper motor

# 启动服务器
sudo ./dex1_1_gripper_server --network eth0
# 简化方式（默认参数）
sudo ./dex1_1_gripper_server

# 运行 `sudo ./test_dex1_1_gripper_server -h` 查看帮助详情。输出为：
# Unitree Dex1-1 Gripper Server Test:
#   -h [ --help ]                produce help message
#   -v [ --version ]             show version
#   -n [ --network ] arg (=eth0) dds networkInterface
#   -l [ --left ]                test left dex1 gripper
#   -r [ --right ]               test right dex1 gripper

# 运行测试示例
sudo ./test_dex1_1_gripper_server --network eth0 -l -r
# 仅测试左侧或右侧夹爪
sudo ./test_dex1_1_gripper_server --network eth0 -l
# 或仅测试右侧夹爪
sudo ./test_dex1_1_gripper_server -r
```

# 3. 📏 标定

> 💡 注意：电机 ID 为 0 时，设定为右侧夹爪； ID 为 1 时，设定为左侧夹爪

闭合夹爪并运行以下命令进行电机标定。

```bash
sudo ./dex1_1_gripper_server -c
```

---

以下是标定过程示例输出。

```bash
unitree@ubuntu:~/dex1_1_service/build$ sudo ./dex1_1_gripper_server -c
[2025-01-01 00:00:26.514] [info] Available Serial Ports: /dev/ttyUSB3, /dev/ttyUSB2, /dev/ttyUSB1, /dev/ttyUSB0
[2025-01-01 00:00:26.669] [info] Detected motors:
[2025-01-01 00:00:26.669] [info]   - Motor ID: 0         Side: Right     Port: /dev/ttyUSB2      cmdTopic: rt/dex1/right/cmd     stateTopic: rt/dex1/right/state
[2025-01-01 00:00:26.669] [info]   - Motor ID: 1         Side: Left      Port: /dev/ttyUSB1      cmdTopic: rt/dex1/left/cmd      stateTopic: rt/dex1/left/state
[2025-01-01 00:00:26.669] [info] ========== Motor Calibration (Motor 1 (index) of 2 (total)) ==========
[2025-01-01 00:00:26.669] [info]   - Motor ID: 0,        Side: Right,    Port: /dev/ttyUSB2
[2025-01-01 00:00:26.669] [info] Please manually close the gripper tightly. 
                                 Then press 's' + Enter to calibrate, or any other key to skip.
>
```

你需要像图中一样手动紧闭夹爪。

<p align="center">
  <a href="https://oss-global-cdn.unitree.com/static/34d3cbce3ab9404cb6c477a43004b269_1717x1407.png">
    <img src="https://oss-global-cdn.unitree.com/static/34d3cbce3ab9404cb6c477a43004b269_1717x1407.png" alt="close gripper" style="width: 45%;">
  </a>
</p>

紧闭合后，按 **s** 键，然后 **Enter**。

```bash
> s
[2025-01-01 00:00:28.024] [info] Calibrating motor 0...
Motor type: MotorType::M4010
Id: 0
Calibration successful!
[2025-01-01 00:00:28.042] [info] Motor 0 calibration successful.
[2025-01-01 00:00:28.042] [info] ========== Motor Calibration (Motor 2 (index) of 2 (total)) ==========
[2025-01-01 00:00:28.042] [info]   - Motor ID: 1,        Side: Left,     Port: /dev/ttyUSB1
[2025-01-01 00:00:28.042] [info] Please manually close the gripper tightly. 
                                 Then press 's' + Enter to calibrate, or any other key to skip.
>
```

与上一步相同，继续标定第二个夹爪。

```bash
> s
[2025-01-01 00:00:28.881] [info] Calibrating motor 1...
Motor type: MotorType::M4010
Id: 1
Calibration successful!
[2025-01-01 00:00:28.903] [info] Motor 1 calibration successful.
[2025-01-01 00:00:28.903] [info] Calibration process completed.
```

检查结果。

```bash
unitree@ubuntu:~/dex1_1_service/build$ sudo ./test_dex1_1_gripper_server -l -r
# 夹爪初始位置应接近零
[2025-01-01 00:00:13.776] [info] Right gripper init at q = 0.001
[2025-01-01 00:00:14.978] [info] Left gripper init at q = 0.000
R= 0.508 L= 0.502
```


# 4. 🚀🚀🚀 开机自启服务

在完成上述设置和配置，并成功测试 dex1_1_gripper_server 后，你可以通过运行以下脚本，将 dex1_1_gripper_server 配置为系统启动时自动运行：

```bash
bash setup_autostart.sh
```

按照脚本中的提示完成配置。


# 5. 🤖 ROS 2 夹爪控制节点

仓库内的 `ros2_ws/` 是一个独立的 colcon 工作区，提供 ament 包 `dex1_gripper_controller`：单节点、独占串口直驱左右两个 M4010 电机，控制律采用**柔顺抓取**（低位置刚度 + 目标位置过驱动）。该节点不依赖任何 DDS，只链接 `rclcpp`、`std_msgs`、`libserialport` 与仓库 `lib/` 下的预编译电机 SDK。

> ⚠️ 该节点会独占串口，**不能**与 `dex1_1_gripper_server` 或任何 `test_*` 程序同时运行，否则会争抢 `/dev/ttyUSB*`。运行前请先停掉它们。
>
> ⚠️ 该节点会驱动真实夹爪动作，请在确认夹爪行程内没有障碍物和人员后再运行。

## 话题接口

| 话题 | 类型 | 说明 |
| --- | --- | --- |
| `/left_gripper_controller/commands`、`/right_gripper_controller/commands` | `std_msgs/msg/Float64` | `1.0` 闭合、`0.0` 张开；中间值按线性插值，超出 `[0, 1]` 会被截断 |
| `/left_gripper_controller/states`、`/right_gripper_controller/states` | `std_msgs/msg/Float64` | `1.0` 闭合、`0.0` 张开（按机械行程归一化）；`publish_raw_state:=true` 时改为原始关节弧度 |

## 构建

```bash
# 注意：构建时不要激活 conda。ROS 2 Humble 依赖 Python 3.10，
# conda 的 Python 3.13 会让 CMake 把 conda 的库目录带进 RUNPATH，
# 导致 libstdc++/libgcc 被 conda 版本劫持。
source /opt/ros/humble/setup.bash
cd ros2_ws
colcon build --symlink-install
source install/setup.bash
```

## 运行

```bash
# 夹爪需要上电，且当前用户要有 /dev/ttyUSB* 的读写权限（sudo 运行，或把用户加入 dialout 组）
ros2 launch dex1_gripper_controller dex1_gripper_controller.launch.py

# 无硬件时先验证话题链路（不访问串口、不驱动夹爪）
ros2 run dex1_gripper_controller dex1_gripper_controller --ros-args -p dry_run:=true

# 收发示例
ros2 topic pub --once /right_gripper_controller/commands std_msgs/msg/Float64 "{data: 1.0}"
ros2 topic echo /right_gripper_controller/states
```

启动后日志会打印检测到的电机（例如 `[left] 检测到电机 id=1，串口 /dev/ttyUSB1`）。某一侧没有检测到只会告警并禁用该侧；两侧都没有则直接退出。

收到命令之前节点持续下发 BRAKE，夹爪处于无力矩状态；命令超过 `command_timeout_ms` 没更新也会自动回退到 BRAKE。Ctrl-C 正常退出时还会再补发 100 ms BRAKE。注意用 `kill -9` 强杀不会走这段逻辑，此时只能依赖电机自身的通讯超时保护，所以夹持物体时请用 Ctrl-C 正常退出。

## 参数

| 参数 | 默认值 | 说明 |
| --- | --- | --- |
| `open_position_rad` | `5.6206` | 完全张开（322°），来自 `dex1_1_gripper_server -c` 标定 |
| `close_position_rad` | `0.0` | 机械完全闭合位 |
| `grasp_overdrive_rad` | `0.3` | 闭合目标越过闭合位的量，即“伸进物体内部”的深度 |
| `kp` | `0.5` | 位置刚度（等效输出侧 N·m/rad） |
| `kd` | `0.05` | 阻尼（等效输出侧 N·m·s/rad） |
| `command_timeout_ms` | `500` | 超过该时间没收到命令就松脱（BRAKE，力矩归零） |
| `control_rate_hz` | `1000.0` | 串口控制频率 |
| `state_publish_rate_hz` | `50.0` | 状态发布频率 |
| `publish_raw_state` | `false` | 置 `true` 时状态话题发原始关节弧度 |
| `dry_run` | `false` | 置 `true` 时不访问串口，仅验证话题链路 |
| `left_enabled` / `right_enabled` | `true` | 是否启用该侧 |
| `left_port` / `right_port` | `""` | 留空则自动扫描 `/dev/ttyUSB*`、`/dev/ttyCH343USB*`、`/dev/ttyACM*` |

参数既可以在 `ros2_ws/src/dex1_gripper_controller/config/dex1_gripper_controller.yaml` 中修改，也可以用 `--ros-args -p 名称:=值` 覆盖。

> ℹ️ 节点会为每个候选串口打印探测结果与耗时（无电机时每次探测耗时约 20 ms）。夹爪在线时该端口通常立即应答；排查接线时可以直接看这几行日志，确认某个 ID 的电机到底挂在哪个 `/dev/ttyUSB*` 上。

## 柔顺抓取原理与调参

闭合时下发的目标位置是 `close_position_rad - grasp_overdrive_rad`（默认 `-0.3 rad`），它在物体“内部”，夹爪被物体挡住后永远到不了该位置。因为节点的齿轮比换算与 `main.cpp` 一致（下发 `kp/gear²`、`q*gear`），`kp` 参数就等于**输出侧的等效刚度**，被挡住后形成的夹紧力约为：

```
夹紧扭矩 τ ≈ kp × (被挡住时剩余的位置误差) ≈ kp × grasp_overdrive_rad
指尖夹紧力 F ≈ τ / 力臂
```

默认 `kp=0.5`、`overdrive=0.3` 对应约 `0.15 N·m`；按 URDF 44.5 mm 行程 / 322° 估算，指端力臂约 8 mm/rad，指尖夹紧力在 10~20 N 量级。**首次上电请先把 `grasp_overdrive_rad` 调到 0.1，并确保夹爪内没有物体**，再按需要逐步增大。

位置刚度调小会让自由行程变慢，接近目标时扭矩也很小，遇到摩擦可能停在目标前几度，这是柔顺抓取的固有取舍；需要更快的空载开合可适当增大 `kp`。

状态话题的归一化基于机械行程 `(open - q) / (open - close)`：`q = open` 时为 `0.0`，`q = close` 时为 `1.0`。所以 `0.0`/`1.0` 命令与状态精确对应，而中间值（例如命令 `0.5`）因过驱动量的存在会有百分之几的偏差，这是实际位置的如实反映。


# ❓ 常见问题

1. `make -j6` 出错：

   ```bash
   unitree@ubuntu:~/dex1_1_service/build$ make -j6
   Scanning dependencies of target dex1_1_gripper_server
   Scanning dependencies of target test_dex1_1_gripper_server
   [ 50%] Building CXX object CMakeFiles/test_dex1_1_gripper_server.dir/test/test_gripper.cpp.o
   [ 50%] Building CXX object CMakeFiles/dex1_1_gripper_server.dir/main.cpp.o
   /home/unitree/dex1_1_service/test/test_gripper.cpp:1:10: fatal error: unitree/idl/go2/MotorCmds_.hpp: No such file or directory
       1 | #include <unitree/idl/go2/MotorCmds_.hpp>
         |          ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
   /home/unitree/dex1_1_service/main.cpp:1:10: fatal error: unitree/idl/go2/MotorCmds_.hpp: No such file or directory
       1 | #include <unitree/idl/go2/MotorCmds_.hpp>
         |          ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
   compilation terminated.
   compilation terminated.
   ```

   该错误说明 unitree_sdk2 头文件未找到。先编译并安装 unitree_sdk2：

   ```bash
   cd ~
   git clone https://github.com/unitreerobotics/unitree_sdk2
   cd unitree_sdk2
   mkdir build & cd build
   cmake ..
   sudo make install
   ```
2. `sudo ./dex1_1_gripper_server` 出错：

   ```bash
   unitree@ubuntu:~/dex1_1_service/build$ sudo ./dex1_1_gripper_server
   [2025-08-14 09:56:53.595] [info] Available Serial Ports: /dev/ttyUSB3, /dev/ttyUSB2, /dev/ttyUSB1, /dev/ttyUSB0
   [2025-08-14 09:56:54.339] [error] Motors not found after multiple attempts.
   # or
   unitree@ubuntu:~/dex1_1_service/build$ sudo ./dex1_1_gripper_server
   [2025-08-14 09:58:12.010] [info] Available Serial Ports: 
   [2025-08-14 09:58:12.010] [warning] No ttyUSB serial ports found.
   ```

   上述两种情况为：

   1. 夹爪电源未连接或线路接触不良。
   2. 夹爪串口板（连接到 G1 USB 口）未连接或线路接触不良。

3. 机器人type-C口插入带有以太网设备的USB Hub设备
  
    该硬件设置下，请注意该驱动的`-n [ --network ] arg (=eth0) dds networkInterface`参数配置。USB Hub设备带来的额外以太网口可能会导致默认的`eth0`网络接口不再是正确的接口。你可以通过`ifconfig`或`ip addr`命令查看当前系统中的`192.168.123.*`网段网络接口，并根据实际情况指定正确的网络接口名称，例如`eth1`等。
    
    注意，自启动脚本`setup_autostart.sh`并没有指定网卡参数，因此使用了默认的`eth0`。如果你的系统中`eth0`不是正确的接口，你需要修改`setup_autostart.sh`脚本，在其中的`ExecStart`行添加正确的网络接口参数，例如：

    ```bash
    ExecStart=$SCRIPT_BIN/dex1_1_gripper_server -n eth1
    ```
