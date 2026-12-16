# NORTHSTAR Robotics safety contract

This first increment implements software command admission only.

## Admission checks

For non-stop application commands, the supervisor requires:
- valid authorization from the trusted caller;
- non-expired command timestamp and no future-issued timestamp;
- healthy watchdog and communications flags;
- no asserted emergency-stop state;
- executable robot state;
- advertised platform capability;
- bounded command payload and finite/reasonable numeric values;
- configured mobile linear/angular velocity bounds for navigation commands.

A stop request is admitted without ordinary motion authorization so that software
controllers can request a controlled stop. This is not an emergency-stop circuit.

## Mandatory physical protections before hardware use

1. Independent, appropriately rated emergency-stop circuit and drive power isolation.
2. Independent watchdog / deadman behavior tested under processor and network failure.
3. Vendor drive safety functions and safe torque off where applicable.
4. Risk assessment for the actual robot, payload, environment, users, and task.
5. Validated joint, speed, acceleration, force, workspace, geofence, and contact limits.
6. Fail-safe behavior for sensor faults, stale measurements, lost communication, and
   power recovery.
7. Authorized recovery procedure and commissioning sign-off.

No cloud service, AI model, fleet coordinator, or software-only supervisor may override
physical safety controls. This code is not safety-certified and must not be used as the
sole protective measure on a physical robot.
