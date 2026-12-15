# NORTHSTAR Darwin System Status Provider

**Branch:** `integration/northstar-darwin-status-provider`  
**Status:** First native, read-only provider increment. Runtime validation is pending CI.

## What is implemented

The C++17 provider in `native/` exposes a deliberately narrow snapshot:

- Darwin kernel name and release via `uname(3)`;
- machine identifier via `uname(3)`;
- product version, logical CPU count, and physical memory size through Darwin `sysctlbyname(3)` keys;
- a machine-readable JSON response and explicit provider state.

The CLI is `northstar-system-status [--json]`. Exit codes are 0 for connected, 1 for provider error, 2 for unsupported platform, and 64 for invalid invocation.

## Portability and safety

- Darwin-only system values are queried only when compiled on Apple/Darwin.
- Non-Darwin builds return `unsupported`; there is intentionally no Linux `/proc` or `/sys` substitute.
- Missing supplemental sysctl values remain empty or zero; they are not inferred.
- No network, telemetry, process launch, privileged operation, filesystem traversal, settings mutation, or boot/update action is performed.
- The provider does not expose serial numbers, hardware UUIDs, usernames, home paths, or other direct identifiers.
- The JSON contract is a provider boundary, not a browser bridge. The existing desktop preview does not yet consume this executable.

## Build and test

From the repository root:

```sh
make -C native all
make -C native test
./native/build/northstar-system-status --json
```

A GitHub Actions workflow is added for Ubuntu and macOS contract builds. Linux is expected to report `unsupported`; macOS is expected to report `connected`. This workflow does not validate PureDarwin 2026.12, x86_64/arm64 QEMU boot, XNU kernel compatibility, or the A/B updater.

## Next integration gates

1. Run the workflow and retain its run ID and exact logs.
2. Validate the sysctl key availability and returned values on the actual PureDarwin target.
3. Add a permission- and versioned IPC adapter only after selecting a supported PureDarwin service mechanism.
4. Connect the UI through an explicit provider transport; never let UI state masquerade as host state.
5. Keep update, rollback, repair, install, shutdown, and restart actions unavailable until their separate authorization and fault-test gates pass.

## Serpantinum reference and licensing boundary

Serpantinum is a Wayland desktop shell whose public repository declares AGPL-3.0-or-later. NORTHSTAR borrows only high-level architectural ideas—separation of shell, background services, and CLI contracts. This increment contains no copied Serpantinum source, QML, assets, or implementation. Any future source reuse requires a separate license and provenance review.
