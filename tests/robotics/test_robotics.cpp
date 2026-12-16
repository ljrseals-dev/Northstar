#include "northstar/robotics/mock_robot.hpp"
#include "northstar/robotics/platforms.hpp"
#include "northstar/robotics/validation.hpp"
#include <cassert>
#include <iostream>
#include <limits>

using namespace northstar::robotics;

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

    std::cout << "NORTHSTAR robotics core tests: PASS (host mock and validation contracts only)\n";
    return 0;
}
