// Copyright (c) 2025, Unitree Robotics Co., Ltd. All rights reserved.

#ifndef DEX1_GRIPPER_CONTROLLER__GRIPPER_MOTOR_HPP_
#define DEX1_GRIPPER_CONTROLLER__GRIPPER_MOTOR_HPP_

#include <memory>
#include <string>
#include <vector>

#include "serialPort/SerialPort.h"
#include "unitreeMotor/unitreeMotor.h"

namespace dex1_gripper_controller
{

/// 单个 M4010 电机（对应一侧夹爪）的控制单元。
///
/// 对外一律使用“输出侧”单位，与 dex1_1_service 的 DDS 接口契约保持一致：
///   - q / dq : 输出侧（关节侧）弧度、弧度每秒
///   - kp/kd  : 输出侧刚度 (N·m/rad)、阻尼 (N·m·s/rad)
///   - tau    : 输出侧扭矩 (N·m)
/// 内部换算与 main.cpp 的 MotorUnit::loop_() 一致：kp/kd 除以 gear_ratio^2，
/// q/dq 乘 gear_ratio，tau 除 gear_ratio（上报方向相反）。
class GripperMotor
{
public:
    GripperMotor(int id, std::shared_ptr<SerialPort> serial, std::string port_name);

    /// 按 main.cpp 的默认参数打开串口。
    static std::shared_ptr<SerialPort> openPort(const std::string & port_name);

    /// 列出 /dev 下白名单内的候选串口（ttyUSB / ttyCH343USB / ttyACM）。
    static std::vector<std::string> listCandidatePorts();

    /// 在已打开的串口上探测指定 id 的电机是否存在。
    /// 探测帧使用 FOC 模式且增益与目标量全部为零，探测本身不会让电机运动。
    static bool probe(int id, SerialPort & serial);

    /// 下发一帧 FOC 命令，参数均为对外接口单位。
    bool sendFoc(float q, float dq, float kp, float kd);

    /// 下发 BRAKE 帧：模式切到 BRAKE、kp/kd/q/dq/tau 全零并置 timeout 位，
    /// 与 main.cpp 的订阅超时路径一致，电机不再输出力矩。
    bool sendBrake();

    float position() const {return position_;}
    float velocity() const {return velocity_;}
    float torque() const {return torque_;}
    float gearRatio() const {return gear_ratio_;}
    int id() const {return id_;}
    const std::string & portName() const {return port_name_;}

private:
    /// 收发一帧并刷新缓存状态，任一环节失败都不会刷新。
    bool exchange();

    int id_;
    float gear_ratio_;
    std::string port_name_;
    std::shared_ptr<SerialPort> serial_;
    MotorCmd cmd_;
    MotorData state_;
    float position_{0.0f};
    float velocity_{0.0f};
    float torque_{0.0f};
};

}  // namespace dex1_gripper_controller

#endif  // DEX1_GRIPPER_CONTROLLER__GRIPPER_MOTOR_HPP_
