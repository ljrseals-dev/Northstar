# NORTHSTAR architecture (prototype)

**Scope:** research design and host-side prototype. This document does not describe a
working PureDarwin boot chain.

## State model

`STABLE → STAGING → PENDING → PROBATION → COMMITTING → STABLE`;
`PENDING/PROBATION → ROLLING_BACK → STABLE`.

The 20-byte NST1 marker contains magic, sequence, state/slot/attempt fields, and CRC32.
Two redundant records are compared and the highest valid sequence is selected.

CRC32 detects accidental corruption; it is not an authenticity or signature mechanism.

## Persistence boundary

The current marker save implementation is a POSIX host-filesystem design using a
same-directory temporary file, file fsync, rename, and parent-directory fsync. This
must not be described as an atomic save on FAT/ESP or as equivalent to UEFI variable
persistence. ESP/FAT rename and flush behavior and OVMF variable update semantics are
unmeasured. The `pa` and `pb` arguments are placeholders until the measurements in
[BOOT-INTEGRATION.md](BOOT-INTEGRATION.md) are complete.

## Boot and recovery boundary

The transaction code and fuzz harness are host-side simulation. They do not execute
inside xnu-loader, select a real root volume, persist a pre-handoff boot attempt, or
recover a failed kernel boot. Userspace cannot recover a kernel that never reaches
launchd.

The COMMITTING crash window remains an open design question: current simulated boot
selection chooses candidate after two healthy reports, but no third-strike rollback
policy has been established if that candidate later fails before finalization.

SQLite history, if implemented later, is diagnostic only and never authoritative for
boot selection.

See [STATUS.md](../STATUS.md) for evidence classifications and
[docs/BOOT-INTEGRATION.md](BOOT-INTEGRATION.md) for measurements still required.
