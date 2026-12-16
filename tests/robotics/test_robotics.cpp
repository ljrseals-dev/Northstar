#include "northstar/robotics/device_session.hpp"
#include "northstar/robotics/mock_robot.hpp"
#include "northstar/robotics/platforms.hpp"
#include "northstar/robotics/validation.hpp"
#include <cassert>
#include <iostream>
#include <limits>

using namespace northstar::robotics;

class FakeByteTransport final : public transport::IByteTransport {
public:
    Result<void> open() override { state_ = transport::LinkState::Open; return Result<void>::success(); }
    Result<void> close() override { state_ = transport::LinkState::Closed; return Result<void>::success(); }
    transport::LinkState state() const override { return state_; }
    Result<std::size_t> write(const std::uint8_t* data, std::size_t size,
                              std::uint64_t deadline_ms) override {
        if (state_ != transport::LinkState::Open || deadline_ms == 0)
            return Result<std::size_t>::failure(ErrorCode::CommunicationLost, "fake transport unavailable");
        bytes.assign(data, data + size);
        return Result<std::size_t>::success(size);
    }
    Result<std::size_t> read(std::uint8_t*, std::size_t, std::uint64_t) override {
        return Result<std::size_t>::failure(ErrorCode::Unsupported, "fake transport has no inbound data");
    }
    std::vector<std::uint8_t> bytes;
private:
    transport::LinkState state_ = transport::LinkState::Closed;
};

int main() {
    mock::MockMobileRobot robot;
    assert(robot.initialize());
    assert(robot.getCapabilities().has(Capability::Navigate));
    assert(!robot.getCapabilities().has(Capability::Manipulate));

    SafetySnapshot safe;
    safe.now_ms = 100;
    safe.authorization_valid = true;

    RobotCommand navigate;
    navigate.kind = CommandKind::Navigate;
    navigate.request_id = "test-1";
    navigate.issued_at_ms = 90;
    navigate.expires_at_ms = 200;
    navigate.authorized = true;
    navigate.values = {0.2, 0.1};
    assert(robot.execute(navigate, safe));
    assert(robot.accepted_commands() == 1);

    RobotCommand expired = navigate;
    expired.expires_at_ms = 100;
    assert(robot.execute(expired, safe).error() == ErrorCode::Expired);

    RobotCommand too_fast = navigate;
    too_fast.values = {2.0, 0.0};
    assert(robot.execute(too_fast, safe).error() == ErrorCode::LimitExceeded);

    SafetySnapshot estop = safe;
    estop.emergency_stop_active = true;
    assert(robot.execute(navigate, estop).error() == ErrorCode::EmergencyStop);

    RobotCommand arm;
    arm.kind = CommandKind::JointPosition;
    arm.issued_at_ms = 90;
    arm.expires_at_ms = 200;
    arm.authorized = true;
    assert(robot.execute(arm, safe).error() == ErrorCode::Unsupported);

    RobotCommand unauth = navigate;
    unauth.authorized = false;
    assert(robot.execute(unauth, safe).error() == ErrorCode::Unauthorized);

    assert(robot.stop());
    assert(robot.getState().mode == RobotMode::Stopped);

    FleetRegistry fleet;
    mock::MockMobileRobot second;
    assert(fleet.add(second));
    assert(fleet.find(second.getInfo().id));
    assert(fleet.add(second).error() == ErrorCode::DuplicateIdentity);

    SensorSample sensor;
    sensor.metadata = {"lidar-1", "range_m", "m", "cal-v1"};
    sensor.timestamp_ms = 95;
    sensor.validity = SensorValidity::Valid;
    sensor.values = {1.25, 2.5};
    assert(validation::validate_sensor_sample(sensor, 100, 20));
    assert(validation::validate_sensor_sample(sensor, 200, 20).error() == ErrorCode::Expired);
    sensor.timestamp_ms = 101;
    assert(validation::validate_sensor_sample(sensor, 100, 20).error() == ErrorCode::InvalidArgument);
    sensor.timestamp_ms = 95;
    sensor.values = {0.5, std::numeric_limits<double>::quiet_NaN()};
    assert(validation::validate_sensor_sample(sensor, 100, 20).error() == ErrorCode::SensorInvalid);
    sensor.values = {1.0};
    sensor.validity = SensorValidity::Disconnected;
    assert(validation::validate_sensor_sample(sensor, 100, 20).error() == ErrorCode::SensorInvalid);

    ActuatorLimits joint_limits{-1.5, 1.5, "rad"};
    assert(validation::validate_actuator_target(joint_limits, 1.0, 100, 200));
    assert(validation::validate_actuator_target(joint_limits, 2.0, 100, 200).error() == ErrorCode::LimitExceeded);
    assert(validation::validate_actuator_target(joint_limits, 0.0, 100, 100).error() == ErrorCode::Expired);

    ProposedTask task;
    task.task_id = "task-1";
    task.model_id = "northstar-local";
    task.model_version = "1.0.0";
    task.model_checksum = "sha256:0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    task.description = "inspect aisle";
    task.expires_at_ms = 200;
    assert(validation::validate_proposed_task(task, 100));
    task.model_checksum = "unverified";
    assert(validation::validate_proposed_task(task, 100).error() == ErrorCode::InvalidArgument);
    task.model_checksum = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    task.expires_at_ms = 100;
    assert(validation::validate_proposed_task(task, 100).error() == ErrorCode::Expired);

    transport::SerialConfiguration serial;
    serial.port = "/dev/ttyUSB0";
    assert(serial.validate());
    serial.baud_rate = 0;
    assert(serial.validate().error() == ErrorCode::InvalidArgument);

    transport::CanFrame can;
    can.identifier = 0x7FF;
    can.size = 8;
    assert(transport::validate_can_frame(can));
    can.identifier = 0x800;
    assert(transport::validate_can_frame(can).error() == ErrorCode::InvalidArgument);
    can.identifier = 0x123;
    can.size = 9;
    assert(transport::validate_can_frame(can).error() == ErrorCode::LimitExceeded);
    can.fd = true;
    can.size = 64;
    assert(transport::validate_can_frame(can));

    protocol::Frame frame;
    frame.type = protocol::MessageType::Command;
    frame.sequence = 0x01020304U;
    frame.payload = {0x10, 0x20, 0x30};
    const auto encoded = protocol::encode(frame);
    assert(encoded);
    const auto decoded = protocol::decode(encoded.value());
    assert(decoded);
    assert(decoded.value().sequence == frame.sequence);
    assert(decoded.value().payload == frame.payload);
    assert(decoded.value().type == frame.type);

    auto corrupted = encoded.value();
    corrupted[12] ^= 0x01;
    assert(protocol::decode(corrupted).error() == ErrorCode::SensorInvalid);
    auto truncated = encoded.value();
    truncated.pop_back();
    assert(protocol::decode(truncated).error() == ErrorCode::InvalidArgument);
    protocol::Frame too_large;
    too_large.payload.resize(protocol::kMaximumPayload + 1);
    assert(protocol::encode(too_large).error() == ErrorCode::LimitExceeded);

    FakeByteTransport byte_transport;
    device::FramedDeviceSession session(byte_transport);
    assert(session.connect());
    device::DeviceCommand device_command;
    device_command.sequence = 42;
    device_command.issued_at_ms = 90;
    device_command.expires_at_ms = 200;
    device_command.authorized = true;
    device_command.payload = {0x01, 0x02};
    assert(session.send(device_command, 100));
    assert(protocol::decode(byte_transport.bytes));
    device_command.authorized = false;
    assert(session.send(device_command, 100).error() == ErrorCode::Unauthorized);
    device_command.authorized = true;
    device_command.expires_at_ms = 100;
    assert(session.send(device_command, 100).error() == ErrorCode::Expired);
    assert(session.disconnect());
    assert(session.send(device_command, 90).error() == ErrorCode::CommunicationLost);

    std::cout << "NORTHSTAR robotics core and device transport tests: PASS (host fakes only; no physical hardware)\n";
    return 0;
}
