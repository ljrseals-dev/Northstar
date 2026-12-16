#ifndef NORTHSTAR_ROBOTICS_VALIDATION_HPP
#define NORTHSTAR_ROBOTICS_VALIDATION_HPP

#include "core.hpp"

namespace northstar { namespace robotics { namespace validation {

inline bool finite_number(double value) {
    return value == value && value <= 1.0e9 && value >= -1.0e9;
}

inline Result<void> validate_sensor_sample(const SensorSample& sample,
                                          std::uint64_t now_ms,
                                          std::uint64_t max_age_ms) {
    const auto& metadata = sample.metadata;
    if (metadata.id.empty() || metadata.data_format.empty() ||
        metadata.units.empty() || metadata.calibration_id.empty()) {
        return Result<void>::failure(ErrorCode::InvalidArgument,
                                     "sensor identity, format, units, and calibration are required");
    }
    if (sample.timestamp_ms > now_ms) {
        return Result<void>::failure(ErrorCode::InvalidArgument,
                                     "sensor timestamp is in the future");
    }
    if (sample.validity == SensorValidity::Disconnected ||
        sample.validity == SensorValidity::Invalid) {
        return Result<void>::failure(ErrorCode::SensorInvalid,
                                     "sensor sample is invalid or disconnected");
    }
    if (sample.validity == SensorValidity::Stale ||
        now_ms - sample.timestamp_ms > max_age_ms) {
        return Result<void>::failure(ErrorCode::Expired,
                                     "sensor sample is stale");
    }
    if (sample.values.empty()) {
        return Result<void>::failure(ErrorCode::SensorInvalid,
                                     "sensor sample contains no measurements");
    }
    for (double value : sample.values) {
        if (!finite_number(value)) {
            return Result<void>::failure(ErrorCode::SensorInvalid,
                                         "sensor sample contains a non-finite or unreasonable value");
        }
    }
    return Result<void>::success();
}

inline Result<void> validate_actuator_target(const ActuatorLimits& limits,
                                             double target,
                                             std::uint64_t now_ms,
                                             std::uint64_t expires_at_ms) {
    if (limits.units.empty() || !finite_number(limits.minimum) ||
        !finite_number(limits.maximum) || limits.minimum > limits.maximum) {
        return Result<void>::failure(ErrorCode::InvalidArgument,
                                     "actuator limits require units and a finite ordered range");
    }
    if (!finite_number(target)) {
        return Result<void>::failure(ErrorCode::InvalidArgument,
                                     "actuator target is non-finite or unreasonable");
    }
    if (target < limits.minimum || target > limits.maximum) {
        return Result<void>::failure(ErrorCode::LimitExceeded,
                                     "actuator target exceeds configured limits");
    }
    if (expires_at_ms <= now_ms) {
        return Result<void>::failure(ErrorCode::Expired,
                                     "actuator command is expired");
    }
    return Result<void>::success();
}

inline bool valid_sha256(const std::string& checksum) {
    const std::string hex = checksum.compare(0, 7, "sha256:") == 0
        ? checksum.substr(7) : checksum;
    if (hex.size() != 64) return false;
    for (char c : hex) {
        const bool digit = c >= '0' && c <= '9';
        const bool lower = c >= 'a' && c <= 'f';
        const bool upper = c >= 'A' && c <= 'F';
        if (!digit && !lower && !upper) return false;
    }
    return true;
}

inline Result<void> validate_proposed_task(const ProposedTask& task,
                                           std::uint64_t now_ms) {
    if (task.task_id.empty() || task.model_id.empty() ||
        task.model_version.empty() || task.description.empty() ||
        !valid_sha256(task.model_checksum)) {
        return Result<void>::failure(ErrorCode::InvalidArgument,
                                     "AI task requires task/model identity, version, description, and SHA-256 checksum");
    }
    if (task.expires_at_ms <= now_ms) {
        return Result<void>::failure(ErrorCode::Expired,
                                     "AI proposed task is expired");
    }
    return Result<void>::success();
}

}}} // namespace northstar::robotics::validation
#endif
