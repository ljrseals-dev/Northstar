#ifndef NORTHSTAR_ROBOTICS_CORE_HPP
#define NORTHSTAR_ROBOTICS_CORE_HPP

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace northstar { namespace robotics {

enum class ErrorCode {
    None, InvalidArgument, Unsupported, NotInitialized, Unauthorized,
    Expired, EmergencyStop, WatchdogFault, CommunicationLost,
    SensorInvalid, LimitExceeded, Faulted, DuplicateIdentity, NotFound
};

template <typename T> class Result {
public:
    static Result success(T value) { return Result(std::move(value), ErrorCode::None, ""); }
    static Result failure(ErrorCode code, std::string message) {
        return Result(T{}, code, std::move(message));
    }
    bool ok() const { return code_ == ErrorCode::None; }
    explicit operator bool() const { return ok(); }
    const T& value() const { return value_; }
    T& value() { return value_; }
    ErrorCode error() const { return code_; }
    const std::string& message() const { return message_; }
private:
    Result(T value, ErrorCode code, std::string message)
        : value_(std::move(value)), code_(code), message_(std::move(message)) {}
    T value_;
    ErrorCode code_;
    std::string message_;
};

template <> class Result<void> {
public:
    static Result success() { return Result(ErrorCode::None, ""); }
    static Result failure(ErrorCode code, std::string message) {
        return Result(code, std::move(message));
    }
    bool ok() const { return code_ == ErrorCode::None; }
    explicit operator bool() const { return ok(); }
    ErrorCode error() const { return code_; }
    const std::string& message() const { return message_; }
private:
    Result(ErrorCode code, std::string message) : code_(code), message_(std::move(message)) {}
    ErrorCode code_;
    std::string message_;
};

enum class RobotCategory {
    Wheeled, Tracked, Manipulator, Humanoid, Quadruped, Legged,
    IndoorService, Industrial, Inspection, Educational, Aerial, Underwater, Custom
};
enum class RobotMode { Offline, Initializing, Idle, Executing, Stopped, Faulted };
enum class Capability {
    Move, Navigate, Manipulate, Grasp, Balance, Fly, Inspect, MapEnvironment,
    PerceiveObjects, ReceiveRemoteTasks, OperateOffline
};
enum class CommandKind { Stop, Navigate, JointPosition, CartesianPose, Grasp, Gait, FlyTo, Inspect };

struct RobotInfo {
    std::string id;
    std::string manufacturer;
    std::string model;
    std::string firmware_version;
    std::string software_version;
    RobotCategory category = RobotCategory::Custom;
};

struct RobotState {
    RobotMode mode = RobotMode::Offline;
    std::uint64_t monotonic_time_ms = 0;
    std::string detail;
};

struct RobotHealth {
    bool healthy = false;
    bool communication_ok = false;
    std::vector<std::string> faults;
};

struct RobotCapabilities {
    std::set<Capability> supported;
    bool has(Capability capability) const { return supported.count(capability) != 0; }
};

struct RobotCommand {
    CommandKind kind = CommandKind::Stop;
    std::string request_id;
    std::uint64_t issued_at_ms = 0;
    std::uint64_t expires_at_ms = 0;
    bool authorized = false;
    // Normalized application-level values only; never raw motor power/PWM.
    std::vector<double> values;
};

struct SafetySnapshot {
    bool emergency_stop_active = false;
    bool watchdog_healthy = true;
    bool communication_healthy = true;
    bool authorization_valid = false;
    std::uint64_t now_ms = 0;
};

struct SafetyLimits {
    double max_linear_speed = 0.5;
    double max_angular_speed = 0.8;
    double max_acceleration = 0.5;
    std::size_t max_command_values = 8;
};

class SafetySupervisor {
public:
    explicit SafetySupervisor(SafetyLimits limits = SafetyLimits{}) : limits_(limits) {}

    Result<void> validate(const RobotCommand& command, const RobotCapabilities& capabilities,
                          const SafetySnapshot& snapshot, RobotMode mode) const {
        if (command.kind == CommandKind::Stop) return Result<void>::success();
        if (snapshot.emergency_stop_active)
            return Result<void>::failure(ErrorCode::EmergencyStop, "independent emergency stop is active");
        if (!snapshot.watchdog_healthy)
            return Result<void>::failure(ErrorCode::WatchdogFault, "watchdog is unhealthy");
        if (!snapshot.communication_healthy)
            return Result<void>::failure(ErrorCode::CommunicationLost, "communication health is not verified");
        if (!snapshot.authorization_valid || !command.authorized)
            return Result<void>::failure(ErrorCode::Unauthorized, "command authorization is not valid");
        if (command.expires_at_ms <= snapshot.now_ms || command.issued_at_ms > snapshot.now_ms)
            return Result<void>::failure(ErrorCode::Expired, "command is expired or issued in the future");
        if (mode == RobotMode::Faulted || mode == RobotMode::Stopped || mode == RobotMode::Offline)
            return Result<void>::failure(ErrorCode::Faulted, "robot is not in an executable state");
        const Capability required = required_capability(command.kind);
        if (!capabilities.has(required))
            return Result<void>::failure(ErrorCode::Unsupported, "robot does not advertise the required capability");
        if (command.values.size() > limits_.max_command_values)
            return Result<void>::failure(ErrorCode::LimitExceeded, "command contains too many values");
        for (double value : command.values) {
            if (!(value == value) || value > 1.0e9 || value < -1.0e9)
                return Result<void>::failure(ErrorCode::InvalidArgument, "command contains a non-finite or unreasonable value");
        }
        if (command.kind == CommandKind::Navigate && command.values.size() >= 2) {
            if (command.values[0] < 0.0 || command.values[0] > limits_.max_linear_speed ||
                command.values[1] < -limits_.max_angular_speed || command.values[1] > limits_.max_angular_speed)
                return Result<void>::failure(ErrorCode::LimitExceeded, "navigation velocity exceeds configured limits");
        }
        return Result<void>::success();
    }
private:
    static Capability required_capability(CommandKind kind) {
        switch (kind) {
            case CommandKind::Stop: return Capability::OperateOffline;
            case CommandKind::Navigate: return Capability::Navigate;
            case CommandKind::JointPosition:
            case CommandKind::CartesianPose: return Capability::Manipulate;
            case CommandKind::Grasp: return Capability::Grasp;
            case CommandKind::Gait: return Capability::Balance;
            case CommandKind::FlyTo: return Capability::Fly;
            case CommandKind::Inspect: return Capability::Inspect;
        }
        return Capability::OperateOffline;
    }
    SafetyLimits limits_;
};

class IRobot {
public:
    virtual ~IRobot() = default;
    virtual RobotInfo getInfo() const = 0;
    virtual RobotState getState() const = 0;
    virtual RobotCapabilities getCapabilities() const = 0;
    virtual Result<void> initialize() = 0;
    virtual Result<void> execute(const RobotCommand& command, const SafetySnapshot& safety) = 0;
    virtual Result<void> stop() = 0;
    virtual Result<RobotHealth> getHealth() const = 0;
};

enum class SensorValidity { Valid, Stale, Invalid, Disconnected };
struct SensorMetadata {
    std::string id;
    std::string data_format;
    std::string units;
    std::string calibration_id;
};
struct SensorSample {
    SensorMetadata metadata;
    std::uint64_t timestamp_ms = 0;
    SensorValidity validity = SensorValidity::Invalid;
    std::vector<double> values;
};
class ISensor {
public:
    virtual ~ISensor() = default;
    virtual SensorMetadata metadata() const = 0;
    virtual Result<SensorSample> read(std::uint64_t now_ms, std::uint64_t max_age_ms) = 0;
};

struct ActuatorLimits { double minimum = 0.0; double maximum = 0.0; std::string units; };
class IActuator {
public:
    virtual ~IActuator() = default;
    virtual std::string id() const = 0;
    virtual ActuatorLimits limits() const = 0;
    virtual Result<void> validate_target(double target) const = 0;
    virtual Result<void> command_target(double target, std::uint64_t expires_at_ms) = 0;
};

// AI can propose a bounded task; only the authorized application/controller may translate
// it to a platform command and pass it through SafetySupervisor.
struct ProposedTask {
    std::string task_id;
    std::string model_id;
    std::string model_version;
    std::string model_checksum;
    std::string description;
    std::uint64_t expires_at_ms = 0;
};

class IPhysicsAdapter {
public:
    virtual ~IPhysicsAdapter() = default;
    virtual bool is_simulation_only() const = 0;
    virtual Result<void> load_robot_model(const std::string& model_id) = 0;
    virtual Result<void> step(std::uint64_t duration_us) = 0;
};

class FleetRegistry {
public:
    Result<void> add(IRobot& robot) {
        const auto id = robot.getInfo().id;
        if (id.empty()) return Result<void>::failure(ErrorCode::InvalidArgument, "robot identity is empty");
        if (robots_.count(id)) return Result<void>::failure(ErrorCode::DuplicateIdentity, "robot identity already registered");
        robots_[id] = &robot;
        return Result<void>::success();
    }
    Result<IRobot*> find(const std::string& id) const {
        const auto it = robots_.find(id);
        if (it == robots_.end()) return Result<IRobot*>::failure(ErrorCode::NotFound, "robot not found");
        return Result<IRobot*>::success(it->second);
    }
private:
    std::map<std::string, IRobot*> robots_;
};

}} // namespace northstar::robotics
#endif
