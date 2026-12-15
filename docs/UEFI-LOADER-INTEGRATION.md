# UEFI loader integration contract

**Status: interface study only. No NORTHSTAR EFI adapter or boot-chain integration is implemented.**

This document records the boundary between NORTHSTAR's host-side recovery prototype and the current PureDarwin `xnu-loader` source inspected for this study. The upstream `main` branch is mutable; every implementation review must pin and record the exact xnu-loader commit before relying on these observations.

## Observed upstream interfaces

The inspected xnu-loader source exposes these relevant operations:

- `app_open_self_volume(AppContext *, EFI_FILE_PROTOCOL **)` obtains the loaded image, resolves its `DeviceHandle` to `EFI_SIMPLE_FILE_SYSTEM_PROTOCOL`, and opens that volume.
- `file_open(root, path, mode, attrs, out_file)` forwards the caller-supplied mode to `EFI_FILE_PROTOCOL.Open`.
- `file_read_all(...)` opens with `EFI_FILE_MODE_READ`, obtains the file size, reads the file into an allocated buffer, and closes it.
- `file_read_all_from_any_volume(...)` enumerates handles supporting `EFI_SIMPLE_FILE_SYSTEM_PROTOCOL`, opens each volume, and attempts a read of the requested path.
- `AppContext` retains pointers to both EFI Boot Services and Runtime Services.

The current loader's `main.c` reads `\\EFI\\BOOT\\boot-args.txt` before calling its `exit_boot_services_retry(...)` path. The later kernel handoff path runs after ExitBootServices. The inspected file helper implementation is read-oriented: it contains no NORTHSTAR marker parser, marker update protocol, or write/flush transaction helper.

These observations establish possible integration points, not a working adapter. The upstream loader is not modified by this project.

## Required NORTHSTAR adapter boundary

A future adapter must remain a separate, explicitly reviewed module and must not silently reuse the POSIX marker persistence implementation.

1. **Pre-handoff read:** read both marker copies while the required EFI filesystem services are still available. Validate format, bounds, CRC, version, and sequence using the shared marker codec only after its EFI portability has been demonstrated.
2. **Decision:** select stable or candidate state using a pure state-machine function. No allocation, filesystem, network, or firmware calls belong inside the decision function.
3. **Attempt persistence:** before handing control to a candidate, persist the incremented attempt state and check every EFI status. If persistence or read-back verification fails, do not hand off to the candidate.
4. **Handoff:** complete all EFI filesystem and variable operations before ExitBootServices. No EFI Boot Services filesystem calls may be assumed available after successful ExitBootServices.
5. **Health confirmation:** a later userspace health service is a separate milestone. It cannot validate a kernel that fails before userspace starts.

## Persistence choices remain unresolved

### ESP files

The current loader proves that its code can open a filesystem volume and read files. Its generic `file_open` forwards a mode argument, but the inspected helper layer does not implement a durable marker writer.

A future writer would need to specify and test the exact sequence for open/create, complete writes, file flush, close, read-back, and handling of partial or failed operations. EFI file flush and firmware/filesystem behavior must be measured on the pinned QEMU/OVMF configuration. Do not assume POSIX rename, fsync, or directory-fsync semantics apply to FAT.

Two marker files reduce dependence on a single file but do not, by themselves, prove atomicity or power-loss safety. The design must account for torn writes, stale copies, equal sequence numbers with conflicting payloads, and interrupted replacement.

### UEFI variables

The inspected application context retains EFI Runtime Services, but this source inspection does not establish that NORTHSTAR currently uses `GetVariable` or `SetVariable`. A variable-backed adapter would need to define the vendor GUID, variable name, attributes, size limits, authentication policy, error handling, and behavior when runtime services are unavailable or reject an update.

Do not treat a successful `SetVariable` return as proof of power-loss durability. Test repeated writes, exhaustion, reset during update, read-back, and firmware-specific behavior under the pinned OVMF build.

## State-machine requirements carried forward

- Attempt state must be durably recorded and verified before candidate handoff.
- A persistence error must fail closed to the last known safe boot path; the precise fallback behavior must be specified before implementation.
- The single-writer assumption must be enforced or replaced with a measured serialization mechanism.
- The COMMITTING crash window and third-strike behavior remain open design questions. This adapter must not invent a policy.
- CRC32 is corruption detection, not authenticity. Marker and slot authenticity require a separately specified trust mechanism.

## Acceptance gates before claiming integration

1. Pin PureDarwin and xnu-loader commits, Nix lock, QEMU and OVMF versions.
2. Build the upstream loader and NORTHSTAR EFI adapter from reproducible source.
3. Add host unit tests for the shared marker codec and state transitions; label them host-only.
4. Add EFI-target compile checks for the adapter; compilation is not runtime proof.
5. Run disposable QEMU/OVMF tests for empty, valid, corrupt, stale, equal-sequence, and conflicting marker copies.
6. Inject failures at every persistence step, including reset between write and flush and between flush and read-back.
7. Prove that candidate handoff never occurs after an attempt-persistence failure.
8. Capture serial logs, disk/ESP hashes, firmware variables before/after, exact commands, and exit status.
9. Separately test successful boot, failed candidate boot, health confirmation, rollback, and the COMMITTING recovery policy.

Until these gates pass, NORTHSTAR remains a host-side A/B recovery prototype and the loader integration status remains **NOT IMPLEMENTED / INSUFFICIENT EVIDENCE**.
