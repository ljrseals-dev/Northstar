#include "northstar/robotics/mock_robot.hpp"
#include "northstar/robotics/platforms.hpp"
#include <cassert>
#include <iostream>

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

    std::cout << "NORTHSTAR robotics core tests: PASS (host mock only)\n";
    return 0;
}
