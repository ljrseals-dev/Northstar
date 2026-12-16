#ifndef NORTHSTAR_ROBOTICS_PLATFORMS_HPP
#define NORTHSTAR_ROBOTICS_PLATFORMS_HPP
#include "core.hpp"

namespace northstar { namespace robotics {

// Distinct contracts prevent a universal "move" operation from being misapplied.
class IMobileBase : public IRobot {
public:
    virtual Result<void> navigate(double linear_mps, double angular_rps,
                                  const SafetySnapshot& safety) = 0;
    virtual Result<void> set_waypoint(double x_m, double y_m, double heading_rad,
                                      const SafetySnapshot& safety) = 0;
};
class ITrackedBase : public IMobileBase {
public:
    virtual Result<void> set_track_velocity(double left_mps, double right_mps,
                                            const SafetySnapshot& safety) = 0;
};
class IManipulator : public IRobot {
public:
    virtual Result<void> move_joints(const std::vector<double>& radians,
                                     const SafetySnapshot& safety) = 0;
    virtual Result<void> move_cartesian(const std::vector<double>& pose,
                                        const SafetySnapshot& safety) = 0;
    virtual Result<void> set_gripper(double normalized_position,
                                     const SafetySnapshot& safety) = 0;
};
class ILeggedRobot : public IRobot {
public:
    virtual Result<void> request_gait(const std::string& gait,
                                      const SafetySnapshot& safety) = 0;
    virtual Result<void> request_posture(const std::string& posture,
                                         const SafetySnapshot& safety) = 0;
};
class IHumanoid : public ILeggedRobot {
public:
    virtual Result<void> set_upper_body_joints(const std::vector<double>& radians,
                                               const SafetySnapshot& safety) = 0;
};
class IAerialRobot : public IRobot {
public:
    virtual Result<void> request_flight_target(double north_m, double east_m, double altitude_m,
                                               const SafetySnapshot& safety) = 0;
    virtual Result<void> set_geofence_enabled(bool enabled) = 0;
};
class IUnderwaterRobot : public IRobot {
public:
    virtual Result<void> request_depth_heading(double depth_m, double heading_rad,
                                               const SafetySnapshot& safety) = 0;
    virtual Result<void> handle_communications_loss() = 0;
};

}} // namespace northstar::robotics
#endif
