// Copyright (c) 2025, Unitree Robotics Co., Ltd. All rights reserved.

#include "dex1_gripper_controller/gripper_motor.hpp"

#include <algorithm>
#include <filesystem>
#include <utility>

namespace dex1_gripper_controller
{
namespace
{

/// 与 main.cpp 的 getAvailableSerialPorts() 保持同一份白名单。
constexpr const char * kSupportedPortPrefixes[] = {
    "/dev/ttyUSB",
    "/dev/ttyCH343USB",  // support new serial hub
    "/dev/ttyACM",       // support unitree H2
};

}  // namespace

GripperMotor::GripperMotor(int id, std::shared_ptr<SerialPort> serial, std::string port_name)
: id_(id), port_name_(std::move(port_name)), serial_(std::move(serial))
{
    gear_ratio_ = queryGearRatio(MotorType::M4010);

    // MotorCmd 的成员没有默认初始化，这里显式清零，避免探测/首帧带出脏值。
    cmd_.motorType = MotorType::M4010;
    cmd_.hex_len = 0;
    cmd_.id = static_cast<unsigned short>(id_);
    cmd_.mode = static_cast<unsigned short>(queryMotorMode(cmd_.motorType, MotorMode::BRAKE));
    cmd_.tau = 0.0f;
    cmd_.dq = 0.0f;
    cmd_.q = 0.0f;
    cmd_.kp = 0.0f;
    cmd_.kd = 0.0f;
    cmd_.timeout = 1;

    state_.motorType = cmd_.motorType;
    state_.correct = false;
}

std::shared_ptr<SerialPort> GripperMotor::openPort(const std::string & port_name)
{
    return std::make_shared<SerialPort>(port_name.c_str());
}

std::vector<std::string> GripperMotor::listCandidatePorts()
{
    std::vector<std::string> ports;

    std::error_code ec;
    std::filesystem::directory_iterator it("/dev", ec);
    if (ec) {
        return ports;
    }

    for (const auto & entry : it) {
        const std::string path = entry.path().string();
        for (const char * prefix : kSupportedPortPrefixes) {
            if (path.rfind(prefix, 0) == 0) {
                ports.push_back(path);
                break;
            }
        }
    }

    std::sort(ports.begin(), ports.end());
    return ports;
}

bool GripperMotor::probe(int id, SerialPort & serial)
{
    MotorCmd cmd;
    MotorData data;

    cmd.motorType = MotorType::M4010;
    cmd.hex_len = 0;
    cmd.id = static_cast<unsigned short>(id);
    cmd.mode = static_cast<unsigned short>(queryMotorMode(cmd.motorType, MotorMode::FOC));
    cmd.tau = 0.0f;
    cmd.dq = 0.0f;
    cmd.q = 0.0f;
    cmd.kp = 0.0f;
    cmd.kd = 0.0f;
    cmd.timeout = 0;

    data.motorType = cmd.motorType;
    data.correct = false;

    return serial.sendRecv(&cmd, &data);
}

bool GripperMotor::sendFoc(float q, float dq, float kp, float kd)
{
    const float gear_sq = gear_ratio_ * gear_ratio_;

    cmd_.mode = static_cast<unsigned short>(queryMotorMode(cmd_.motorType, MotorMode::FOC));
    cmd_.kp = kp / gear_sq;
    cmd_.kd = kd / gear_sq;
    cmd_.q = q * gear_ratio_;
    cmd_.dq = dq * gear_ratio_;
    cmd_.tau = 0.0f;
    cmd_.timeout = 0;

    return exchange();
}

bool GripperMotor::sendBrake()
{
    cmd_.mode = static_cast<unsigned short>(queryMotorMode(cmd_.motorType, MotorMode::BRAKE));
    cmd_.kp = 0.0f;
    cmd_.kd = 0.0f;
    cmd_.q = 0.0f;
    cmd_.dq = 0.0f;
    cmd_.tau = 0.0f;
    cmd_.timeout = 1;

    return exchange();
}

bool GripperMotor::exchange()
{
    const bool ok = serial_->sendRecv(&cmd_, &state_);
    if (!ok) {
        return false;
    }

    position_ = state_.q / gear_ratio_;
    velocity_ = state_.dq / gear_ratio_;
    torque_ = state_.tau * gear_ratio_;
    return true;
}

}  // namespace dex1_gripper_controller
