# NORTHSTAR — PureDarwin Self-Updating / Self-Healing OS

**Package type:** architecture starter kit with initial desktop and native-service implementation  
**Status:** desktop preview merged; read-only Darwin provider and launchd/Mach service under review — not a bootable image  
**Target:** PureDarwin 2026.12 / Darwin 25.5 / XNU 12377  
**Architectures:** x86_64 and arm64 under QEMU

## Purpose

NORTHSTAR is a proposed update, rollback, health-monitoring, and recovery layer for PureDarwin. This package is intended to be uploaded into a dedicated implementation repository. It preserves the upstream PureDarwin source and build system rather than replacing them.

The package contains:
- this project README;
- an A/B slot and update architecture diagram;
- a transaction and boot-state diagram;
- integration notes and acceptance gates;
- a self-contained NORTHSTAR Desktop browser preview and Control Center under [`desktop/`](desktop/);
- the desktop/native-adapter boundary and verification record in [`docs/NORTHSTAR-DESKTOP-INTEGRATION.md`](docs/NORTHSTAR-DESKTOP-INTEGRATION.md);
- the read-only Darwin status provider, launchd/Mach service, and build/test notes under [`native/`](native/) and [`docs/NORTHSTAR-DARWIN-SYSTEM-PROVIDER.md`](docs/NORTHSTAR-DARWIN-SYSTEM-PROVIDER.md);
- the pinned PureDarwin 2026.12 x86_64 and arm64-virt image verification and QEMU acceptance plan in [`docs/PUREDARWIN-2026.12-VALIDATION.md`](docs/PUREDARWIN-2026.12-VALIDATION.md).

The diagrams are explanatory design assets, not evidence that the components already exist.

## Core design

1. **A/B system slots:** update only the inactive slot. The currently active slot remains untouched during staging.
2. **Authenticated update metadata:** use a TUF-style trust and freshness model. Verify metadata, signatures, versions, target hashes, and lengths before writing an update.
3. **Two-boot probation:** boot the candidate as untrusted; commit only after the required health checks pass across the defined probation boots.
4. **Boot-owned fallback:** the boot-selection layer must enforce bounded attempts and select the last known-good slot if the candidate fails before userspace starts.
5. **Persistent data separation:** keep user data and mutable application state outside the immutable system slots. Define and test migration compatibility.
6. **MAPE-K healing loop:** Monitor, Analyze, Plan, Execute, and Knowledge. Execution is policy-bounded, auditable, and must not create an unbounded repair loop.
7. **SQLite history:** record events and diagnostics for observability. SQLite is not the authoritative boot-state store.
8. **CLI:** proposed commands are `status`, `update`, `commit`, `rollback --check`, and `diagnose`.

## Boot and update transaction

- Read the current boot state and validate its integrity.
- Fetch and authenticate metadata; reject invalid signatures, expired metadata, rollback/replay, and mismatched target hashes.
- Stage the verified update into the inactive slot.
- Flush and independently verify the staged slot.
- Atomically persist a pending transaction record and request candidate activation.
- Boot the candidate with a bounded attempt policy.
- Run bounded health probes. Commit only after the policy's required successful probation boots.
- On a failed probe or exhausted attempt budget, return to the previous known-good slot.
- Resolve interrupted transactions idempotently on the next boot.

The bootloader/firmware path must provide fallback for failures that occur before the kernel or userspace health service can run. A userspace daemon alone cannot recover a machine that never reaches userspace.

## State model

`STABLE → STAGING → PENDING → PROBATION → COMMITTING → STABLE`

Failure from `PENDING` or `PROBATION` transitions through `ROLLING_BACK` to `STABLE` on the previous slot. An interrupted operation must be safely resumable or resolvable after reboot. A transaction marker is cleared only after a durable terminal resolution.

## PureDarwin integration constraints

- Preserve upstream Nix build definitions and boot flow; integrate through a narrowly scoped overlay or upstream-compatible changes.
- PureDarwin's x86_64 and arm64-virt boot paths must be treated as separate integration targets until proven otherwise.
- The upstream xnu-loader repository is x86_64-focused; do not assume it provides the arm64 loader path.
- Current upstream Secure Boot coverage has been documented as checking the shim and loader, not every kernel-side artifact. NORTHSTAR must not claim end-to-end verified boot until the kernel collection, ramdisk, trust cache, device tree, and boot arguments are covered by an authenticated chain.
- UEFI variables are not automatically durable, atomic, or anti-rollback counters. Validate behavior under OVMF and AAVMF, including power interruption and variable-store loss.
- The existing root-remount behavior must be reconciled with an immutable system-slot design before enabling slot immutability.
- Some arm64 images may use a different root or ramdisk arrangement. Confirm the exact image layout before implementing slot writes.

## Proposed component boundaries

| Area | Responsibility |
|---|---|
| Boot state | Slot identity, transaction marker, bounded attempt state |
| Slot selector | Choose candidate or last-known-good slot |
| Metadata verifier | Authenticate trust chain, freshness, target length and digest |
| Slot writer | Write only inactive slot; flush and verify |
| Transaction manager | Stage, activate, commit, rollback, crash recovery |
| Health probes | Bounded boot and service checks |
| MAPE-K controller | Policy-limited diagnosis and remediation planning |
| Knowledge/history | Desired state and SQLite event history |
| CLI | Human-readable status, update, commit, rollback check, diagnostics |

These are proposed boundaries, not claims about existing upstream APIs or source files.

## Safety invariants

- Never write to the active slot during staging.
- Never activate an update before all required metadata and target verification succeeds.
- Never commit a candidate before probation health checks pass.
- Keep rollback bounded and deterministic.
- Treat the boot-selection layer as responsible for pre-userspace fallback.
- Keep mutable user data separate from system slots.
- Do not let SQLite become the sole source of boot truth.
- Redact credentials, tokens, and private paths from diagnostics.
- Do not run repair actions without explicit policy authorization and an auditable reason.

## Fault-injection acceptance matrix

At minimum, test:
- corrupt target bytes; wrong target digest or length;
- invalid, expired, replayed, or rollback metadata;
- interrupted inactive-slot writes;
- power loss after slot verification and during activation;
- torn or missing transaction state;
- candidate kernel failure before userspace;
- candidate boot-health failure and exhausted attempt count;
- repeated service crash or failed health probe;
- storage I/O errors and read-only media;
- SQLite corruption (history must not prevent boot fallback);
- power loss during rollback and repeated reboot during recovery;
- UEFI variable-store loss or non-persistence on both OVMF and AAVMF.

Each test needs an explicit expected slot, transaction state, and recovery result. Do not mark a test passed until it has actually run on the relevant target.

## Build and validation plan

### M0 — upstream baseline
- Fork PureDarwin and record the exact upstream commit and development branch.
- Build the unmodified x86_64 image and arm64-virt image.
- Boot both under their documented QEMU firmware configurations.
- Save exact build logs, image hashes, and boot evidence.

### M1 — boot selection and A/B foundation
- Document actual disk/ESP/root layouts for both architectures.
- Implement a minimal, bounded slot-selection state record.
- Demonstrate fallback under QEMU fault injection before adding update networking.

### M2 — update trust
- Add offline metadata verification and replay/expiry rejection tests.
- Keep target acquisition and slot writing disabled until verification passes.

### M3 — transaction and probation
- Add inactive-slot staging, durable pending state, two-boot probation, commit, and rollback.
- Test power-loss recovery at every durable transition.

### M4 — health and healing
- Add bounded health probes and a policy-only MAPE-K controller.
- Require explicit policy for any repair action.

### M5 — CLI and history
- Add the proposed CLI and SQLite event history.
- Ensure history failure cannot compromise boot selection or rollback.

### M6 — fault injection and release qualification
- Run the full fault matrix on x86_64 and arm64 QEMU.
- Publish logs, image hashes, test identifiers, and known limitations.

## Recovery limits and residual risks

No A/B design can guarantee recovery from every failure. Both slots may be corrupted; the ESP or firmware may fail; persistent boot variables may be lost; storage may be physically damaged; trust roots may be compromised; data migrations may be irreversible; or a compromised kernel may falsify health reports. Recovery media and a documented manual restore path remain necessary.

## Current implementation status

- Desktop browser preview: **implemented and merged to `main`** (PR #1)
- Native read-only Darwin system provider: **implemented; Ubuntu and macOS CI build/tests passed**
- Per-user launchd/Mach IPC status service and client: **macOS 15 launchd activation and request/reply smoke test passed**
- PureDarwin 2026.12 x86_64 and arm64-virt QEMU validation: **NOT RUN; pinned test plan added**
- PureDarwin source fork and Nix integration: **not yet implemented**
- Bootable NORTHSTAR image: **not implemented**
- PureDarwin x86_64 / arm64-virt QEMU boot tests: **NOT RUN**
- A/B updater, slot writer, boot rollback, and self-healing execution: **NOT IMPLEMENTED**
- Fault-injection tests: **NOT RUN**

Do not describe this package as a working updater, self-healing OS, production-ready system, or bootable release.

## Suggested repository placement

Upload the contents of this archive at the root of a dedicated NORTHSTAR implementation repository, or place the documentation under `docs/northstar/` in a PureDarwin fork. Keep the implementation branch based on the actual upstream development branch. Preserve the research repository as the architecture and evidence record if its read-only scope remains in force.

## Upstream references

- PureDarwin: https://github.com/PureDarwin/PureDarwin
- PureDarwin website and handbook: https://puredarwin.org/
- PureDarwin xnu-loader: https://github.com/PureDarwin/xnu-loader
- Release notes: https://puredarwin.org/handbook/release-notes/2026.12.html
- Status: https://puredarwin.org/handbook/status.html
