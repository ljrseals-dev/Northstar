# NORTHSTAR Darwin System Status Provider

**Branch:** `integration/northstar-darwin-status-provider`  
**Status:** Read-only provider and initial per-user XPC service implementation. PureDarwin runtime validation is pending.

## What is implemented

The C++17 provider in `native/` exposes a deliberately narrow snapshot:

- Darwin kernel name and release via `uname(3)`;
- machine architecture via `uname(3)`;
- product version, logical CPU count, and physical memory size through Darwin `sysctlbyname(3)` keys;
- a machine-readable JSON response and explicit provider state.

The CLI is `northstar-system-status [--json]`. Exit codes are 0 for connected, 1 for provider error, 2 for unsupported platform, and 64 for invalid invocation.

On Darwin, `make -C native all` also builds:

- `northstar-system-status-service`: a per-user launchd Mach service using XPC;
- `northstar-system-status-xpc`: a client that requests the current snapshot.

The protocol is versioned (version 1) and exposes one operation, `status`. The service returns a JSON snapshot only. Unknown operations and protocol versions are rejected. No general command execution is exposed.

## launchd registration

`native/launchd/org.northstar.system-status.plist.in` is a template, not an installed service. The packaging step must substitute `@NORTHSTAR_LIBEXEC_DIR@` with the actual immutable install path, validate the resulting plist, and install it in the user's LaunchAgents directory. It is intentionally a per-user job, not a system LaunchDaemon and not a root service.

Do not load the template before substituting and validating its executable path. This repository does not yet include a PureDarwin Nix package or an installer.

## Portability and safety

- Darwin-only system values and XPC code are compiled only on Darwin.
- Non-Darwin builds return `unsupported`; there is intentionally no Linux `/proc`, `/sys`, or D-Bus substitute.
- Missing supplemental sysctl values remain empty or zero; they are not inferred.
- The XPC service has no network listener, telemetry, process-launch API, privileged operation, filesystem traversal, settings mutation, or boot/update action.
- The service does not expose serial numbers, hardware UUIDs, usernames, home paths, or other direct identifiers.
- The browser preview does not yet connect to the XPC client. A reviewed native UI bridge is a separate integration step.

## Build and test

From the repository root:

```sh
make -C native all
make -C native test
./native/build/northstar-system-status --json
```

On Darwin, `make all` also compiles the XPC service and client. On Linux, only the portable status CLI and contract test are built; the provider reports `unsupported`.

GitHub Actions tests Ubuntu and macOS. macOS CI validates the XPC code against the runner's SDK, not PureDarwin itself. PureDarwin 2026.12 x86_64 and arm64-virt must still be built and tested independently.

## Next integration gates

1. Complete macOS CI and inspect compiler output for both XPC binaries.
2. Package the service plist with a resolved executable path and validate it using the target's `plutil`.
3. Test launchd activation and XPC request/reply on PureDarwin x86_64.
4. Repeat on PureDarwin arm64-virt; do not infer architecture parity from macOS CI.
5. Connect the Control Center only through a separately reviewed native bridge; do not expose arbitrary XPC methods to the browser.
6. Keep update, rollback, repair, install, shutdown, and restart actions unavailable until their separate authorization and fault-test gates pass.

## Serpantinum reference and licensing boundary

Serpantinum is a Wayland desktop shell whose public repository declares AGPL-3.0-or-later. NORTHSTAR borrows only high-level architectural ideas—separation of shell, background services, and CLI contracts. This increment contains no copied Serpantinum source, QML, assets, or implementation. Any future source reuse requires a separate license and provenance review.
