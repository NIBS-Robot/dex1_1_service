# AGENTS.md

本文件面向在本仓库中工作的 AI 编码助手（Codex 等）。目标：在不驱动硬件造成意外动作、不破坏对外 DDS 接口的前提下，把改动一次做对。

## 项目是什么

`dex1_1_service` 是宇树 Dex1_1 二指夹爪的 **serial2dds 桥接服务**：进程独占串口，在串口上读写 M4010 电机，并把它翻译成 DDS 话题上的命令与状态。

- 一个夹爪对应一个 M4010 电机：电机 ID `0` = 右夹爪，ID `1` = 左夹爪。
- 命令话题：`rt/dex1/right/cmd`、`rt/dex1/left/cmd`（`unitree_go::msg::dds_::MotorCmds_`，数组长度 1）。
- 状态话题：`rt/dex1/right/state`、`rt/dex1/left/state`（`MotorStates_`，数组长度 1）。
- 控制循环：`MotorUnit` 内 `RecurrentThread` 以 2000 Hz 运行；订阅超时（`sub_->isTimeout()`）时切到 `BRAKE` 并把 `kp/kd/q/dq/tau` 清零。
- 齿轮比换算集中在 `MotorUnit::loop_()`：下发方向 `kp/kd` 除以 `gear_ratio^2`，`q/dq` 乘 `gear_ratio`，`tau` 除 `gear_ratio`；上报方向相反。这里等价于对外接口契约，没有充分理由不要改动换算关系。

## 目录职责

| 路径 | 说明 |
| --- | --- |
| `main.cpp` | 唯一的生产可执行文件：串口扫描、电机探测、DDS 收发、校准流程 |
| `include/param.h` | 命令行解析（`param::helper` / `param::helper_test`）、`VERSION`、日志级别设置 |
| `include/dds/` | 对 unitree_sdk2 的 Publisher / Subscription 封装 |
| `include/serialPort/`、`include/unitreeMotor/`、`include/crc/`、`include/IOPort/` | 串口与电机驱动的 vendor 代码，属于上游同步内容 |
| `lib/` | 预编译的 `libUnitreeMotorSDK_*.so` 与 libserialport 离线 deb 包 |
| `test/` | 可执行示例与脚本（`test_gripper.cpp`、`test_gripper2.cpp`、`test_gripper_sub.py`），**不是**自动化测试套件 |
| `urdf/` | `dex1_1.urdf` 与网格文件，仅供可视化，不参与构建 |
| `bin/` | 构建产物输出目录（已被 `.gitignore` 忽略） |
| `build/` | CMake 构建目录（已被忽略） |
| `setup_autostart.sh` | 生成并安装 systemd 自启服务 `dex1_gripper.service` |

## 构建

```bash
mkdir -p build && cd build
cmake ..                       # Debug 构建：cmake -DCMAKE_BUILD_TYPE=Debug ..
make -j$(nproc)
```

产物落在仓库根的 `bin/`（由 `CMAKE_RUNTIME_OUTPUT_DIRECTORY` 指定），不在 `build/` 下。

- 依赖：`libserialport-dev`、`libspdlog-dev`、`libboost-all-dev`、`libyaml-cpp-dev`、`libfmt-dev`；`lib/` 下的 deb 是 libserialport 的离线替代安装包。
- 还需要预先编译安装 `unitree_sdk2`（提供 `/usr/local/include/ddscxx` 与 `unitree/idl/...` 头文件）。报 `unitree/idl/go2/MotorCmds_.hpp: No such file` 就是它没装。
- 交叉架构：`aarch64` 链接 `libUnitreeMotorSDK_Arm64.so`，其余链接 `libUnitreeMotorSDK_Linux64.so`；不要互换或替换这两个预编译库。
- `NDEBUG`（Release）决定日志级别为 `info`，Debug 为 `debug`。

## 运行与验证

```bash
sudo ./bin/dex1_1_gripper_server --network eth0      # 启动服务
sudo ./bin/dex1_1_gripper_server -c                  # 校准（交互式）
sudo ./bin/test_dex1_1_gripper_server -l -r          # 左+右夹爪来回运动示例
```

本仓库**没有单元测试框架**，`test/` 下的程序是硬件在环示例。因此验证方式按改动类型区分：

1. 纯逻辑/编译类改动：至少保证 `cmake --build build -j$(nproc)` 通过，无新增 warning。
2. 涉及串口、DDS 话题、控制循环的改动：必须说明需要实机验证，并在实机运行后确认日志中出现 `Detected motors:` 且 `test_dex1_1_gripper_server -l -r` 能正常往返。
3. 涉及 URDF 的改动：用 RViz 加载 `urdf/dex1_1.urdf` 检查。

## 硬件安全（最重要）

以下操作都会让真实夹爪动作，**未经用户明确同意不要执行**：启动 `dex1_1_gripper_server`、运行任何 `test_*` 可执行文件、使用 `-c` 校准。它们需要通过 `sudo` 访问 `/dev/tty*`，并依赖夹爪已上电、串口板已连接。

校准（`-c`）必须有人在现场把夹爪捏紧后按 `s` + Enter，禁止以非交互方式自动化执行。

## 代码约定

- C++17，4 空格缩进，沿用现有 K&R 风格（函数/类左花括号不换行）。
- 命名：类 `PascalCase`（如 `MotorUnit`）；成员变量尾随下划线（如 `gear_ratio_`）；私有方法尾随下划线（如 `detectMotors_()`）。
- 日志统一走 `spdlog`；`std::cout` 只用于 CLI 帮助与校准交互提示。不要新增 `printf` 调试输出。
- `include/` 下的 vendor 代码（`crc/`、`serialPort/`、`unitreeMotor/`、`dds/`）尽量保持最小 diff，便于与上游比对。
- 新增源文件时，同步在 `CMakeLists.txt` 中注册 target。
- `include/param.h` 中的 `VERSION` 在用户可见行为变化时同步更新。
- 文档是双语的：`README.md`（英）与 `README_zh-CN.md`（中）。改动命令、参数或使用流程时，两份都要更新。

## Git 约定

- 主分支 `main`；`origin` 指向上游 `unitreerobotics/dex1_1_service`，视为只读参考，不要 force push 或重写历史。
- 提交信息沿用现有风格：`[update]` / `[fix]` / `[add]` / `[upgrade]` 前缀 + 英文简述。
- 不要提交 `build/`、`bin/` 与任何密钥、凭证。

## 常见坑

- 默认网卡是 `eth0`。若通过带网口的 USB Hub 接入机器人，需先用 `ip addr` 确认 `192.168.123.*` 所在接口，再用 `-n eth1` 指定；`setup_autostart.sh` 生成的 `ExecStart` 不传 `-n`，这种情况需要手动改脚本。
- 串口白名单在 `main.cpp` 的 `getAvailableSerialPorts()`：`/dev/ttyUSB`、`/dev/ttyCH343USB`、`/dev/ttyACM`。新增串口芯片型号时扩展这里。
- `Motors not found after multiple attempts.` 通常是夹爪未上电或串口板未连接，不是代码问题。
- `test/test_gripper_sub.py` 依赖 `unitree_sdk2py` 与 `logging_mp`，不属于 C++ 构建范围。

## 许可证

BSD 3-Clause（见 `LICENSE`）。新增文件保留宇树版权头，例如 `// Copyright (c) 2025, Unitree Robotics Co., Ltd. All rights reserved.`
