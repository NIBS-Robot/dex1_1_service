<div align="center">
  <h1 align="center">
    <a href="https://www.unitree.com/Dex1-1" target="_blank">Dex1_1 Service</a>
  </h1>
  <a href="https://www.unitree.com/" target="_blank">
    <img src="https://www.unitree.com/images/0079f8938336436e955ea3a98c4e1e59.svg" alt="Unitree LOGO" width="15%">
  </a>
  <p align="center">
    <a> English </a> | <a href="README_zh-CN.md">中文</a> </a>
  </p>
</div>

# 0. 📖 Introduction

This is a serial2dds service for the Dex1_1 gripper.

The Dex1_1 is a parallel two-finger gripper developed by Unitree. It uses a single unitree M4010 motor to drive the gripper.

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





# 1. 📦 Installation

```bash
# at user development computing unit PC2 (NVIDIA Jetson Orin NX board)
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

> 💡 Note: The `lib` directory provides offline packages for `sudo apt install libserialport-dev` (Ubuntu 22.04), for both `arm64` (Jetson) and `amd64` (x86_64) machines. If you have trouble installing `libserialport`, you can try installing these two deb packages. Install `libserialport0` first, then `libserialport-dev`:
> ```bash
> # arm64 (NVIDIA Jetson Orin NX)
> sudo dpkg -i lib/libserialport0_0.1.1-3_arm64.deb
> sudo dpkg -i lib/libserialport-dev_0.1.1-3_arm64.deb
>
> # amd64 / x86_64 PC
> sudo dpkg -i lib/libserialport0_0.1.1-3_amd64.deb
> sudo dpkg -i lib/libserialport-dev_0.1.1-3_amd64.deb
> ```

# 2. 🚀 Launch

```bash
# Run `sudo ./dex1_1_gripper_server -h` for details. The output will be:
# Unitree Dex1-1 Gripper Server:
#   -h [ --help ]                produce help message
#   -v [ --version ]             show version
#   -n [ --network ] arg (=eth0) dds networkInterface
#   -c [ --calibration ]         calibrate the gripper motor

# start server
sudo ./dex1_1_gripper_server --network eth0
# Simplified (defaults apply)
sudo ./dex1_1_gripper_server

# Run `sudo ./test_dex1_1_gripper_server -h` for details. The output will be:
# Unitree Dex1-1 Gripper Server Test:
#   -h [ --help ]                produce help message
#   -v [ --version ]             show version
#   -n [ --network ] arg (=eth0) dds networkInterface
#   -l [ --left ]                test left dex1 gripper
#   -r [ --right ]               test right dex1 gripper

# run test examples
sudo ./test_dex1_1_gripper_server --network eth0 -l -r
# Test only the left side or the right side individually.
sudo ./test_dex1_1_gripper_server --network eth0 -l
# or test only the right side or the right side individually.
sudo ./test_dex1_1_gripper_server -r
```

# 3. 📏 Calibration

> 💡 Note: When the motor ID is 0, it corresponds to the right gripper; when the ID is 1, it corresponds to the left gripper.

Close the gripper and run the following command to calibrate the gripper.

```bash
sudo ./dex1_1_gripper_server -c
```

------

Here is an example output from a calibration process.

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

You need to manually close the gripper tightly, just like shown in the picture.

<p align="center">
  <a href="https://oss-global-cdn.unitree.com/static/34d3cbce3ab9404cb6c477a43004b269_1717x1407.png">
    <img src="https://oss-global-cdn.unitree.com/static/34d3cbce3ab9404cb6c477a43004b269_1717x1407.png" alt="close gripper" style="width: 45%;">
  </a>
</p>

After closing it, press the **s** key and then **Enter**.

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

Same as the previous step, continue calibrating the second one.

```bash
> s
[2025-01-01 00:00:28.881] [info] Calibrating motor 1...
Motor type: MotorType::M4010
Id: 1
Calibration successful!
[2025-01-01 00:00:28.903] [info] Motor 1 calibration successful.
[2025-01-01 00:00:28.903] [info] Calibration process completed.
```


Check results.

```bash
unitree@ubuntu:~/dex1_1_service/build$ sudo ./test_dex1_1_gripper_server -l -r
# The gripper’s initial position should be near zero.
[2025-01-01 00:00:13.776] [info] Right gripper init at q = 0.001
[2025-01-01 00:00:14.978] [info] Left gripper init at q = 0.000
R= 0.508 L= 0.502
```


# 4. 🚀🚀🚀 Automatic Startup Service
After completing the above setup and configuration, and successfully testing dex1_1_gripper_server, you can configure the dex1_1_gripper_server to start automatically on system boot by running the following script:

```bash
bash setup_autostart.sh
```

Follow the prompts in the script to complete your configuration.


# 5. 🤖 ROS 2 Gripper Control Node

The in-repo `ros2_ws/` is a standalone colcon workspace providing the ament package `dex1_gripper_controller`: a single node that owns the serial port and drives both M4010 motors directly, using **compliant grasping** (low position stiffness plus an overdriven target position). The node has no DDS dependency at all; it links only `rclcpp`, `std_msgs`, `libserialport` and the prebuilt motor SDK in the repo's `lib/`.

> ⚠️ The node takes exclusive ownership of the serial port. It must **not** run at the same time as `dex1_1_gripper_server` or any of the `test_*` programs, otherwise they will fight over `/dev/ttyUSB*`. Stop them first.
>
> ⚠️ The node moves real hardware. Make sure nothing and nobody is inside the gripper's travel range before running it.

## Topics

| Topic | Type | Description |
| --- | --- | --- |
| `/left_gripper_controller/commands`, `/right_gripper_controller/commands` | `std_msgs/msg/Float64` | `1.0` closes, `0.0` opens; intermediate values are interpolated linearly and clamped to `[0, 1]` |
| `/left_gripper_controller/states`, `/right_gripper_controller/states` | `std_msgs/msg/Float64` | `1.0` closed, `0.0` open (normalized over the mechanical travel); with `publish_raw_state:=true` it reports raw joint radians instead |

## Build

```bash
# Do NOT build with conda activated. ROS 2 Humble relies on Python 3.10, and
# conda's Python 3.13 makes CMake leak conda's lib directory into RUNPATH,
# which then hijacks libstdc++/libgcc.
source /opt/ros/humble/setup.bash
cd ros2_ws
colcon build --symlink-install
source install/setup.bash
```

## Run

```bash
# The gripper must be powered, and the current user needs read/write access to
# /dev/ttyUSB* (run with sudo, or add the user to the dialout group).
ros2 launch dex1_gripper_controller dex1_gripper_controller.launch.py

# Verify the topic wiring without hardware (no serial access, no motion)
ros2 run dex1_gripper_controller dex1_gripper_controller --ros-args -p dry_run:=true

# Send / receive example
ros2 topic pub --once /right_gripper_controller/commands std_msgs/msg/Float64 "{data: 1.0}"
ros2 topic echo /right_gripper_controller/states
```

At startup the node logs the motors it detected (for example `[left] 检测到电机 id=1，串口 /dev/ttyUSB1`). A missing side is only warned about and gets disabled; if neither side is found the node exits.

Until the first command arrives the node keeps sending BRAKE, so the gripper stays unpowered (no holding torque); if commands stop arriving for longer than `command_timeout_ms` it falls back to BRAKE as well. A clean Ctrl-C additionally sends BRAKE for 100 ms. Note that `kill -9` bypasses that path and only the motor's own communication-timeout protection remains, so prefer Ctrl-C when the gripper is holding something.

## Parameters

| Parameter | Default | Description |
| --- | --- | --- |
| `open_position_rad` | `5.6206` | Fully open (322°), from `dex1_1_gripper_server -c` calibration |
| `close_position_rad` | `0.0` | Mechanical fully-closed position |
| `grasp_overdrive_rad` | `0.3` | How far the closing target goes past the closed position, i.e. how deep it reaches "into the object" |
| `kp` | `0.5` | Position stiffness (equivalent output-side N·m/rad) |
| `kd` | `0.05` | Damping (equivalent output-side N·m·s/rad) |
| `command_timeout_ms` | `500` | Release (BRAKE, zero torque) if no command arrives within this time |
| `control_rate_hz` | `1000.0` | Serial control loop rate |
| `state_publish_rate_hz` | `50.0` | State publish rate |
| `publish_raw_state` | `false` | `true` publishes raw joint radians instead of the normalized value |
| `dry_run` | `false` | `true` skips the serial port entirely and only exercises the topics |
| `left_enabled` / `right_enabled` | `true` | Enable or disable a side |
| `left_port` / `right_port` | `""` | Empty means auto-scan `/dev/ttyUSB*`, `/dev/ttyCH343USB*`, `/dev/ttyACM*` |

Parameters can be edited in `ros2_ws/src/dex1_gripper_controller/config/dex1_gripper_controller.yaml` or overridden with `--ros-args -p name:=value`.

> ℹ️ The node logs the result and duration of every port probe (a probe on a port without a motor takes about 20 ms). A port that has a gripper answers immediately; when debugging wiring you can read those lines to see which `/dev/ttyUSB*` a given motor ID is on.

## How compliant grasping works, and how to tune it

When closing, the target sent to the motor is `close_position_rad - grasp_overdrive_rad` (default `-0.3 rad`). That position is physically "inside the object", so the gripper can never reach it. Because the node applies the same gear-ratio contract as `main.cpp` (downlink `kp/gear²`, `q*gear`), the `kp` parameter is exactly the **equivalent output-side stiffness**, and the steady-state force once the object blocks the fingers is approximately:

```
grip torque τ ≈ kp × (remaining position error while blocked) ≈ kp × grasp_overdrive_rad
fingertip force F ≈ τ / lever arm
```

With the defaults (`kp=0.5`, `overdrive=0.3`) that is about `0.15 N·m`; estimating the lever arm as ~8 mm/rad from the URDF travel (44.5 mm over 322°), the fingertip force is on the order of 10–20 N. **For the first power-up, set `grasp_overdrive_rad` to 0.1 and make sure the gripper is empty**, then increase it as needed.

A low position stiffness also means slower free travel, and near the target the torque is small enough that friction may stop the fingers a few degrees short. That is an inherent trade-off of compliant grasping; raise `kp` if you need faster free-space motion.

The state topic is normalized over the mechanical travel as `(open - q) / (open - close)`: `0.0` at `q = open` and `1.0` at `q = close`. The `0.0`/`1.0` commands therefore map exactly onto the state, while intermediate values (for example a command of `0.5`) differ by a few percent because of the overdrive amount — the state faithfully reports the actual position.


# ❓ FAQ
1. Error when `make -j6`:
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
    This error mentions that the unitree_sdk2 headfile could not be found. First compile and install unitree_sdk2:
    ```bash
    cd ~
    git clone https://github.com/unitreerobotics/unitree_sdk2
    cd unitree_sdk2
    mkdir build & cd build
    cmake ..
    sudo make install
    ```
2. Error when `sudo ./dex1_1_gripper_server`:
    ```bash
    unitree@ubuntu:~/dex1_1_service/build$ sudo ./dex1_1_gripper_server
    [2025-08-14 09:56:53.595] [info] Available Serial Ports: /dev/ttyUSB3, /dev/ttyUSB2, /dev/ttyUSB1, /dev/ttyUSB0
    [2025-08-14 09:56:54.339] [error] Motors not found after multiple attempts.
    # or
    unitree@ubuntu:~/dex1_1_service/build$ sudo ./dex1_1_gripper_server
    [2025-08-14 09:58:12.010] [info] Available Serial Ports: 
    [2025-08-14 09:58:12.010] [warning] No ttyUSB serial ports found.
    ```
    The two situations described above are:  
    1. The gripper power is not connected.  
    2. The gripper serial board (which connects to the G1 USB port) is not connected.
3. A USB hub with an Ethernet device is plugged into the robot's Type-C port:

    In this hardware setup, pay attention to the driver's `-n [ --network ] arg (=eth0) dds networkInterface` parameter. The extra Ethernet interface introduced by the USB hub may cause the default `eth0` to no longer be the correct interface. You can use `ifconfig` or `ip addr` to check which interface currently has an IP address in the `192.168.123.*` subnet, and then specify the correct network interface name according to the actual system configuration, such as `eth1`.

    Note that the auto-start script `setup_autostart.sh` does not specify a network interface parameter, so it uses the default `eth0`. If `eth0` is not the correct interface on your system, you need to modify `setup_autostart.sh` and add the correct network interface parameter to the `ExecStart` line, for example:

    ```bash
    ExecStart=$SCRIPT_BIN/dex1_1_gripper_server -n eth1
    ```
