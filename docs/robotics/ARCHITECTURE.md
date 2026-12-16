# NORTHSTAR Robotics architecture — initial foundation

## Repository boundary

The existing NORTHSTAR repository is a C11 boot/recovery prototype. Robotics is an
isolated C++17 subsystem under `include/northstar/robotics`; it does not alter or
claim integration with the boot chain, PureDarwin, or a physical robot runtime.

## Implemented contracts

- `core.hpp`: result/error contract, robot identity/state/category, explicit capability
  set, expiring application-level commands, safety gate, sensor/actuator contracts,
  AI proposed-task metadata, physics adapter boundary, and in-process fleet registry.
- `platforms.hpp`: distinct mobile, tracked, manipulator, legged, humanoid, aerial,
  and underwater control contracts. They are interfaces, not vendor drivers.
- `mock_robot.hpp`: deterministic wheeled mock supporting navigation only.
- `tests/robotics`: host tests for capability rejection, authorization, expiration,
  emergency-stop state, velocity bounds, stop state, and fleet identity.

## Safety boundary

The software supervisor is a command admission layer, not a certified safety system.
A production robot requires independently enforced hardware emergency stop, watchdog,
drive-enable interlock, validated safety-rated controls where applicable, and a
robot/application-specific risk assessment. The mock stop method is not an emergency
stop and does not stop physical equipment.

AI output is only a proposed task. It has no raw actuator API. A trusted controller
must authenticate and authorize the request, validate freshness and platform
capabilities, then route it through the safety supervisor and vendor controller.

## Explicitly not implemented

No physics engine, collision solver, perception model, local/remote inference runtime,
ROS 2 transport, serial/CAN/Ethernet driver, vendor SDK, navigation planner, kinematics,
real sensor driver, actuator driver, fleet network service, secure remote protocol,
flight controller, underwater controller, or physical hardware test is included.

The physics interface is a boundary only; it must be adapted to a separately verified
existing engine before a second physics engine is considered. Simulation outcomes must
never be reported as physical outcomes.
