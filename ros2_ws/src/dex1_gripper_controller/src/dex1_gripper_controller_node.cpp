// Copyright (c) 2025, Unitree Robotics Co., Ltd. All rights reserved.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64.hpp>

#include "dex1_gripper_controller/gripper_motor.hpp"

namespace dex1_gripper_controller
{
namespace
{

constexpr int kDetectAttempts = 3;
constexpr auto kDetectRetryDelay = std::chrono::milliseconds(50);
constexpr auto kShutdownBrakeDuration = std::chrono::milliseconds(100);
constexpr auto kShutdownBrakePeriod = std::chrono::milliseconds(1);
constexpr int kThrottleMs = 2000;

int64_t steadyNowNs()
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

}  // namespace

/// Dex1-1 夹爪 ROS 2 控制节点。
///
/// 单节点、独占串口直驱左右两个 M4010 电机：订阅 /{left,right}_gripper_controller/commands
/// (std_msgs/Float64, 1.0=闭合 / 0.0=张开)，发布 /{left,right}_gripper_controller/states。
/// 采用低位置刚度的柔顺抓取：把闭合目标位置设在物体“内部”（过驱动），
/// 依靠虚拟弹簧的形变产生稳定、温和的夹紧力。
class GripperControllerNode : public rclcpp::Node
{
public:
    GripperControllerNode()
    : rclcpp::Node("dex1_gripper_controller")
    {
        declareParameters_();
    }

    /// 校验参数、探测电机、按可用性创建话题。返回 false 表示没有可用电机。
    bool initialize();

    /// 启动控制线程。
    void start();

    /// 停止控制线程并让电机松脱。
    void stop();

private:
    struct Side
    {
        std::string name;
        int motor_id{0};
        std::string command_topic;
        std::string state_topic;
        std::string port_parameter;
        bool requested{true};
        bool active{false};
        std::shared_ptr<GripperMotor> motor;
        rclcpp::Subscription<std_msgs::msg::Float64>::SharedPtr subscription;
        rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr publisher;
        std::atomic<float> command{0.0f};
        std::atomic<bool> command_received{false};
        std::atomic<int64_t> last_command_ns{0};
        float position{0.0f};
    };

    void declareParameters_();
    void configureSides_();
    void bindSide_(
        Side & side, const std::vector<std::string> & ports,
        std::map<std::string, std::shared_ptr<SerialPort>> & opened);
    void createInterfaces_(Side & side);
    void commandCallback_(Side & side, const std_msgs::msg::Float64 & msg);
    void controlLoop_();
    void controlTick_(int64_t now_ns);
    void publishStates_();
    float normalizedState_(float q) const;

    Side left_;
    Side right_;
    std::vector<Side *> sides_;

    // ---------- 参数 ----------
    bool dry_run_{false};
    double open_position_rad_{5.6206};
    double close_position_rad_{0.0};
    double grasp_overdrive_rad_{0.3};
    double kp_{0.5};
    double kd_{0.05};
    int command_timeout_ms_{500};
    double control_rate_hz_{1000.0};
    double state_publish_rate_hz_{50.0};
    bool publish_raw_state_{false};
    std::string left_port_param_;
    std::string right_port_param_;

    std::thread control_thread_;
    std::atomic<bool> running_{false};
};

void GripperControllerNode::declareParameters_()
{
    dry_run_ = declare_parameter<bool>("dry_run", false);
    open_position_rad_ = declare_parameter<double>("open_position_rad", 5.6206);
    close_position_rad_ = declare_parameter<double>("close_position_rad", 0.0);
    grasp_overdrive_rad_ = declare_parameter<double>("grasp_overdrive_rad", 0.3);
    kp_ = declare_parameter<double>("kp", 0.5);
    kd_ = declare_parameter<double>("kd", 0.05);
    command_timeout_ms_ = declare_parameter<int>("command_timeout_ms", 500);
    control_rate_hz_ = declare_parameter<double>("control_rate_hz", 1000.0);
    state_publish_rate_hz_ = declare_parameter<double>("state_publish_rate_hz", 50.0);
    publish_raw_state_ = declare_parameter<bool>("publish_raw_state", false);
    left_.requested = declare_parameter<bool>("left_enabled", true);
    right_.requested = declare_parameter<bool>("right_enabled", true);
    left_port_param_ = declare_parameter<std::string>("left_port", "");
    right_port_param_ = declare_parameter<std::string>("right_port", "");
}

void GripperControllerNode::configureSides_()
{
    // 与 dex1_1_service 一致：电机 ID 0 = 右侧夹爪，ID 1 = 左侧夹爪。
    left_.name = "left";
    left_.motor_id = 1;
    left_.command_topic = "/left_gripper_controller/commands";
    left_.state_topic = "/left_gripper_controller/states";
    left_.port_parameter = left_port_param_;

    right_.name = "right";
    right_.motor_id = 0;
    right_.command_topic = "/right_gripper_controller/commands";
    right_.state_topic = "/right_gripper_controller/states";
    right_.port_parameter = right_port_param_;

    sides_ = {&left_, &right_};
}

bool GripperControllerNode::initialize()
{
    configureSides_();

    if (!(control_rate_hz_ > 0.0) || !(state_publish_rate_hz_ > 0.0)) {
        RCLCPP_FATAL(
            get_logger(), "control_rate_hz / state_publish_rate_hz 必须为正数 (%.3f / %.3f)",
            control_rate_hz_, state_publish_rate_hz_);
        return false;
    }
    if (command_timeout_ms_ < 0) {
        RCLCPP_FATAL(get_logger(), "command_timeout_ms 不能为负数 (%d)", command_timeout_ms_);
        return false;
    }
    if (std::fabs(open_position_rad_ - close_position_rad_) < 1e-6) {
        RCLCPP_FATAL(
            get_logger(), "open_position_rad 必须与 close_position_rad 不同 (%.4f)",
            open_position_rad_);
        return false;
    }

    if (dry_run_) {
        RCLCPP_WARN(
            get_logger(),
            "dry_run 已开启：不访问串口，状态按理想跟随回吐，仅用于验证话题链路。");
        for (Side * side : sides_) {
            side->active = side->requested;
        }
    } else {
        const std::vector<std::string> auto_ports = GripperMotor::listCandidatePorts();
        std::map<std::string, std::shared_ptr<SerialPort>> opened;

        std::string joined_ports;
        for (const auto & port : auto_ports) {
            if (!joined_ports.empty()) {
                joined_ports += ", ";
            }
            joined_ports += port;
        }
        RCLCPP_INFO(
            get_logger(), "候选串口 %zu 个，最多探测 %d 轮：%s", auto_ports.size(), kDetectAttempts,
            joined_ports.empty() ? "(无)" : joined_ports.c_str());

        for (Side * side : sides_) {
            if (!side->requested) {
                RCLCPP_INFO(get_logger(), "[%s] 已由参数禁用，跳过。", side->name.c_str());
                continue;
            }

            std::vector<std::string> ports;
            if (!side->port_parameter.empty()) {
                ports.push_back(side->port_parameter);
            } else {
                ports = auto_ports;
            }

            if (ports.empty()) {
                RCLCPP_WARN(
                    get_logger(), "[%s] 没有候选串口（ttyUSB/ttyCH343USB/ttyACM），该侧被禁用。",
                    side->name.c_str());
                continue;
            }

            bindSide_(*side, ports, opened);
        }

        const auto active_count = std::count_if(
            sides_.begin(), sides_.end(), [](const Side * side) {return side->active;});
        if (active_count == 0) {
            RCLCPP_FATAL(get_logger(), "Motors not found after multiple attempts.");
            return false;
        }
    }

    for (Side * side : sides_) {
        if (side->active) {
            createInterfaces_(*side);
        }
    }

    RCLCPP_INFO(
        get_logger(),
        "配置: open=%.4f rad, close=%.4f rad, overdrive=%.4f rad, kp=%.3f, kd=%.3f, "
        "timeout=%d ms, dry_run=%s",
        open_position_rad_, close_position_rad_, grasp_overdrive_rad_, kp_, kd_,
        command_timeout_ms_, dry_run_ ? "true" : "false");

    return true;
}

void GripperControllerNode::bindSide_(
    Side & side, const std::vector<std::string> & ports,
    std::map<std::string, std::shared_ptr<SerialPort>> & opened)
{
    for (int attempt = 0; attempt < kDetectAttempts && !side.active; ++attempt) {
        for (const auto & port : ports) {
            std::shared_ptr<SerialPort> serial;
            const auto it = opened.find(port);
            if (it != opened.end()) {
                serial = it->second;
            } else {
                try {
                    serial = GripperMotor::openPort(port);
                } catch (const std::exception & e) {
                    RCLCPP_WARN(
                        get_logger(), "打开串口 %s 失败: %s", port.c_str(), e.what());
                    continue;
                }
                opened.emplace(port, serial);
            }

            bool found = false;
            const auto probe_start = std::chrono::steady_clock::now();
            try {
                found = GripperMotor::probe(side.motor_id, *serial);
            } catch (const std::exception & e) {
                RCLCPP_WARN(
                    get_logger(), "在 %s 上探测电机 id %d 失败: %s", port.c_str(),
                    side.motor_id, e.what());
                continue;
            }
            const auto probe_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - probe_start).count();

            if (found) {
                side.motor = std::make_shared<GripperMotor>(side.motor_id, serial, port);
                side.active = true;
                RCLCPP_INFO(
                    get_logger(), "[%s] 检测到电机 id=%d，串口 %s，齿轮比 %.1f（探测耗时 %ld ms）",
                    side.name.c_str(), side.motor_id, port.c_str(), side.motor->gearRatio(),
                    static_cast<long>(probe_ms));
                break;
            }

            // 该 SDK 每次 sendRecv 都会重配波特率，在没有电机的端口上会明显偏慢，
            // 因此把每次探测的结果和耗时打出来，避免启动阶段长时间无输出。
            RCLCPP_INFO(
                get_logger(), "[%s] 第 %d 轮探测 %s 上的电机 id=%d：无响应（%ld ms）",
                side.name.c_str(), attempt + 1, port.c_str(), side.motor_id,
                static_cast<long>(probe_ms));
        }

        if (!side.active && attempt + 1 < kDetectAttempts) {
            std::this_thread::sleep_for(kDetectRetryDelay);
        }
    }

    if (!side.active) {
        RCLCPP_WARN(
            get_logger(), "[%s] 未找到电机 id=%d，该侧被禁用（请检查夹爪供电与串口板连接）。",
            side.name.c_str(), side.motor_id);
    }
}

void GripperControllerNode::createInterfaces_(Side & side)
{
    rclcpp::QoS qos(rclcpp::KeepLast(1));
    qos.reliable();

    side.subscription = create_subscription<std_msgs::msg::Float64>(
        side.command_topic, qos,
        [this, &side](const std_msgs::msg::Float64 & msg) {commandCallback_(side, msg);});
    side.publisher = create_publisher<std_msgs::msg::Float64>(side.state_topic, qos);

    RCLCPP_INFO(
        get_logger(), "[%s] 命令话题 %s，状态话题 %s", side.name.c_str(),
        side.command_topic.c_str(), side.state_topic.c_str());
}

void GripperControllerNode::commandCallback_(Side & side, const std_msgs::msg::Float64 & msg)
{
    if (!std::isfinite(msg.data)) {
        RCLCPP_WARN_THROTTLE(
            get_logger(), *get_clock(), kThrottleMs, "[%s] 忽略非有限命令值。",
            side.name.c_str());
        return;
    }

    const double clamped = std::min(1.0, std::max(0.0, msg.data));
    if (clamped != msg.data) {
        RCLCPP_WARN_THROTTLE(
            get_logger(), *get_clock(), kThrottleMs,
            "[%s] 命令 %.3f 超出 [0, 1]，已截断为 %.3f。", side.name.c_str(), msg.data, clamped);
    }

    side.command.store(static_cast<float>(clamped));
    side.last_command_ns.store(steadyNowNs());
    side.command_received.store(true);
}

void GripperControllerNode::controlLoop_()
{
    const auto period = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<double>(1.0 / control_rate_hz_));
    const auto publish_period = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<double>(1.0 / state_publish_rate_hz_));

    auto next_tick = std::chrono::steady_clock::now();
    auto next_publish = next_tick + publish_period;

    while (running_.load() && rclcpp::ok()) {
        next_tick += period;

        controlTick_(steadyNowNs());

        const auto now = std::chrono::steady_clock::now();
        if (now >= next_publish) {
            publishStates_();
            next_publish = now + publish_period;
        }

        if (now >= next_tick) {
            // 周期跟不上（例如串口阻塞），重置节拍而不是累积追赶。
            next_tick = now;
        } else {
            std::this_thread::sleep_until(next_tick);
        }
    }
}

void GripperControllerNode::controlTick_(int64_t now_ns)
{
    const int64_t timeout_ns = static_cast<int64_t>(command_timeout_ms_) * 1000000LL;
    const float open_target = static_cast<float>(open_position_rad_);
    // 闭合目标刻意设在机械闭合位“内部”，被物体挡住时形成持续的弹簧夹紧力。
    const float close_target =
        static_cast<float>(close_position_rad_ - grasp_overdrive_rad_);

    for (Side * side : sides_) {
        if (!side->active) {
            continue;
        }

        const bool engaged = side->command_received.load() &&
            (now_ns - side->last_command_ns.load()) <= timeout_ns;

        if (!engaged) {
            // 尚未收到命令或命令超时：松脱，位置保持上一帧读数。
            if (side->motor && !side->motor->sendBrake()) {
                RCLCPP_WARN_THROTTLE(
                    get_logger(), *get_clock(), kThrottleMs,
                    "[%s] BRAKE 帧收发失败。", side->name.c_str());
            }
            continue;
        }

        const float c = side->command.load();
        const float target = open_target + c * (close_target - open_target);

        if (side->motor) {
            if (!side->motor->sendFoc(target, 0.0f, static_cast<float>(kp_), static_cast<float>(kd_))) {
                RCLCPP_WARN_THROTTLE(
                    get_logger(), *get_clock(), kThrottleMs,
                    "[%s] FOC 帧收发失败。", side->name.c_str());
            }
            side->position = side->motor->position();
        } else {
            // dry_run：把目标位当作理想跟随结果。
            side->position = target;
        }
    }
}

void GripperControllerNode::publishStates_()
{
    for (Side * side : sides_) {
        if (!side->active || !side->publisher) {
            continue;
        }

        std_msgs::msg::Float64 msg;
        msg.data = publish_raw_state_ ?
            static_cast<double>(side->position) :
            static_cast<double>(normalizedState_(side->position));
        side->publisher->publish(msg);
    }
}

float GripperControllerNode::normalizedState_(float q) const
{
    const float open = static_cast<float>(open_position_rad_);
    const float close = static_cast<float>(close_position_rad_);
    const float value = (open - q) / (open - close);
    return std::min(1.0f, std::max(0.0f, value));
}

void GripperControllerNode::start()
{
    running_.store(true);
    control_thread_ = std::thread(&GripperControllerNode::controlLoop_, this);
}

void GripperControllerNode::stop()
{
    running_.store(false);
    if (control_thread_.joinable()) {
        control_thread_.join();
    }

    // 退出一致性：再发一段 BRAKE，确保控制线程结束后电机确实松脱。
    for (Side * side : sides_) {
        if (!side->motor) {
            continue;
        }

        const auto deadline = std::chrono::steady_clock::now() + kShutdownBrakeDuration;
        while (std::chrono::steady_clock::now() < deadline) {
            side->motor->sendBrake();
            std::this_thread::sleep_for(kShutdownBrakePeriod);
        }
        RCLCPP_INFO(get_logger(), "[%s] 已发送 BRAKE，电机松脱。", side->name.c_str());
    }
}

}  // namespace dex1_gripper_controller

int main(int argc, char ** argv)
{
    rclcpp::init(argc, argv);

    auto node = std::make_shared<dex1_gripper_controller::GripperControllerNode>();
    if (!node->initialize()) {
        rclcpp::shutdown();
        return 1;
    }

    node->start();
    rclcpp::spin(node);
    node->stop();

    rclcpp::shutdown();
    return 0;
}
