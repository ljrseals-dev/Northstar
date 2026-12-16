# NORTHSTAR Robotics — hardware abstraction and device transport

## Scope

This increment adds reusable C++17 transport contracts and a small framed protocol
codec. It does not add a POSIX serial driver, SocketCAN driver, vendor SDK, or physical
device support. Platform-specific I/O is deliberately behind interfaces so an adapter
can be implemented and tested against a documented device protocol without coupling
the robotics core to a particular operating system.

## Transport contracts

- `IByteTransport` provides bounded-deadline byte reads and writes.
- `ISerialTransport` adds explicit port, baud, data-bit, parity, stop-bit and timeout
  configuration. The configuration validator rejects incomplete or out-of-range values.
- `ICanTransport` exchanges typed CAN frames. Frame validation distinguishes standard
  11-bit and extended 29-bit identifiers and classic 8-byte versus CAN-FD 64-byte data.
- Every implementation must report link state, honor deadlines, report partial writes,
  and transition to Faulted or Closed on unrecoverable I/O errors.

## NORTHSTAR framed protocol v1

Frame layout, all multi-byte integers big-endian:

| Field | Bytes | Meaning |
|---|---:|---|
| Magic | 4 | ASCII `NSRB` |
| Version | 1 | Protocol version, currently 1 |
| Type | 1 | Message type 1–8 |
| Sequence | 4 | Request/response correlation sequence |
| Payload length | 2 | Unsigned payload length, maximum 4096 |
| Payload | N | Message-specific opaque bytes |
| CRC-32 | 4 | IEEE CRC-32 over header and payload |

The codec rejects unknown versions/types, inconsistent lengths, oversized payloads,
truncated frames, bad magic and checksum mismatches. CRC-32 detects accidental
corruption; it is not authentication, authorization, encryption or replay protection.

## Command path

A device command must be authorized by the trusted application/controller and have a
valid issue time and expiry. The session refuses closed transports, future-dated or
expired commands, unauthorized commands, unsupported message types, and partial frame
writes. The caller must still perform robot capability checks, safety supervision and
platform-specific validation before constructing a device command.

This session is a transport boundary, not a safety controller. Do not expose it directly
to AI models, remote clients or public networks. A production network protocol requires
authenticated identity, cryptographic integrity, replay protection, key lifecycle and
authorization. A production serial/CAN deployment requires a threat model and physical
bus access controls appropriate to the application.

## Adapter implementation order

1. Fake byte transport (host tests only).
2. OS-specific serial transport after the target OS and serial device are selected.
3. CAN transport after controller, transceiver, bitrate, CAN-FD mode and bus topology
   are confirmed.
4. Device-specific protocol adapter using the manufacturer's published protocol.
5. Hardware-in-the-loop validation with emergency stop, watchdog and drive interlocks.

## Evidence boundary

Host codec and fake-transport tests do not prove serial/CAN interoperability, timing,
electrical compatibility, device identity authenticity, safety, or hardware operation.
No physical robot is supported by this increment until a named device, firmware,
protocol revision, adapter implementation and physical acceptance record are present.
