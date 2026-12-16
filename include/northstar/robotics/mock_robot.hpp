#ifndef NORTHSTAR_ROBOTICS_MOCK_ROBOT_HPP
#define NORTHSTAR_ROBOTICS_MOCK_ROBOT_HPP
#include "core.hpp"

namespace northstar { namespace robotics { namespace mock {

class MockMobileRobot final : public IRobot {
public:
    MockMobileRobot() {
        info_.id = "northstar-mock-mobile-001";
        info_.manufacturer = "NORTHSTAR";
        info_.model = "DeterministicMockMobile";
        info_.firmware_version = "mock";
        info_.software_version = "robotics-core-0.1";
        info_.category = RobotCategory::Wheeled;
        capabilities_.supported = {Capability::Move, Capability::Navigate, Capability::MapEnvironment,
                                   Capability::OperateOffline};
    }
    RobotInfo getInfo() const override { return info_; }
    RobotState getState() const override { return state_; }
    RobotCapabilities getCapabilities() const override { return capabilities_; }
    Result<void> initialize() override {
        if (info_.id.empty()) return Result<void>::failure(ErrorCode::InvalidArgument, "missing mock identity");
        state_.mode = RobotMode::Idle;
        state_.detail = "deterministic mock; no physical hardware";
        return Result<void>::success();
    }
    Result<void> execute(const RobotCommand& command, const SafetySnapshot& safety) override {
        if (command.kind == CommandKind::Stop) return stop();
        const auto valid = supervisor_.validate(command, capabilities_, safety, state_.mode);
        if (!valid) return valid;
        if (command.kind != CommandKind::Navigate)
            return Result<void>::failure(ErrorCode::Unsupported, "mock mobile robot implements navigation only");
        state_.mode = RobotMode::Executing;
        state_.detail = "simulated navigation command accepted";
        ++accepted_commands_;
        return Result<void>::success();
    }
    Result<void> stop() override {
        state_.mode = RobotMode::Stopped;
        state_.detail = "stop requested on mock adapter; not a physical emergency stop";
        return Result<void>::success();
    }
    Result<RobotHealth> getHealth() const override {
        RobotHealth health;
        health.healthy = true;
        health.communication_ok = true;
        return Result<RobotHealth>::success(health);
    }
    std::size_t accepted_commands() const { return accepted_commands_; }
private:
    RobotInfo info_;
    RobotState state_;
    RobotCapabilities capabilities_;
    SafetySupervisor supervisor_;
    std::size_t accepted_commands_ = 0;
};

}}} // namespace northstar::robotics::mock
#endif
