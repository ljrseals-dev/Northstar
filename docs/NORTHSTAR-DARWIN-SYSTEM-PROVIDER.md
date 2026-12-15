# NORTHSTAR Darwin System Status Provider

**Branch:** `integration/northstar-darwin-status-provider`  
**Status:** Read-only provider and initial per-user launchd/Mach IPC implementation. PureDarwin runtime validation is pending.

## What is implemented

The C++17 provider in `native/` exposes a deliberately narrow snapshot:

- Darwin kernel name and release via `uname(3)`;
- machine architecture via `uname(3)`;
- product version, logical CPU count, and physical memory size through Darwin `sysctlbyname(3)` keys;
- a machine-readable JSON response and explicit provider state.

The CLI is `northstar-system-status [--json]`. Exit codes are 0 for connected, 1 for provider error, 2 for unsupported platform, and 64 for invalid invocation.

On Darwin, `make -C native all` also builds:

- `northstar-system-status-service`: a per-user launchd Mach service using the Mach message API;
- `northstar-system-status-ipc`: a client that requests the current snapshot.

The fixed-size protocol is versioned (version 1) and exposes one operation, `snapshot`. Requests and replies use fixed message IDs and a bounded JSON buffer. Both receive buffers reserve space for the Mach message trailer, as required by the receive API. Unknown operations and protocol versions are rejected. No general command execution is exposed. The client uses a finite request timeout.

## Why Mach IPC rather than XPC

PureDarwin 2026.12 release notes describe XPC and launchd support. However, the archived `PureDarwin/XPC` source currently visible in its `master` branch contains an explicit placeholder in `xpc_connection_set_event_handler` for missing `Block_copy()` support. NORTHSTAR therefore does not assume that the XPC event-handler path is operational on the target. The first transport uses the lower-level Mach/bootstrap APIs and still requires runtime validation on PureDarwin.

Reference: `https://github.com/PureDarwin/XPC/blob/master/src/libxpc/xpc_connection.c`.

## launchd registration

`native/launchd/org.northstar.system-status.plist.in` is a template, not an installed service. The packaging step must substitute `@NORTHSTAR_LIBEXEC_DIR@` with the actual immutable install path, validate the resulting plist, and install it in the user's LaunchAgents directory. It is intentionally a per-user job, not a system LaunchDaemon and not a root service.

Do not load the template before substituting and validating its executable path. This repository does not yet include a PureDarwin Nix package or an installer.

## Portability and safety

- Darwin-only system values and Mach IPC code are compiled only on Darwin.
- Non-Darwin builds return `unsupported`; there is intentionally no Linux `/proc`, `/sys`, or D-Bus substitute.
- Missing supplemental sysctl values remain empty or zero; they are not inferred.
- The service has no network listener, telemetry, process-launch API, privileged operation, filesystem traversal, settings mutation, or boot/update action.
- The service does not expose serial numbers, hardware UUIDs, usernames, home paths, or other direct identifiers.
- The browser preview does not yet connect to the IPC client. A reviewed native UI bridge is a separate integration step.

## Build and test

From the repository root:

```sh
make -C native all
make -C native test
./native/build/northstar-system-status --json
```

On Darwin, `make all` also compiles the Mach service and client. On Linux, only the portable status CLI and contract test are built; the provider reports `unsupported`.

GitHub Actions builds and tests on Ubuntu and macOS. On macOS it also substitutes the LaunchAgent template, validates it with `plutil`, bootstraps the per-user job, and performs a real Mach request/reply through the client. This validates the runner's Darwin environment, not PureDarwin itself. PureDarwin 2026.12 x86_64 and arm64-virt must still be built and tested independently.

## Next integration gates

1. Run launchd activation, bootstrap registration, and request/reply on PureDarwin x86_64.
2. Repeat on PureDarwin arm64-virt; do not infer architecture parity from macOS CI.
3. Add a PureDarwin Nix package with immutable paths and service lifecycle integration.
4. Connect the Control Center only through a separately reviewed native bridge; do not expose arbitrary Mach operations to the browser.
5. Keep update, rollback, repair, install, shutdown, and restart actions unavailable until their separate authorization and fault-test gates pass.

## Serpantinum reference and licensing boundary

Serpantinum is a Wayland desktop shell whose public repository declares AGPL-3.0-or-later. NORTHSTAR borrows only high-level architectural ideas—separation of shell, background services, and CLI contracts. This increment contains no copied Serpantinum source, QML, assets, or implementation. Any future source reuse requires a separate license and provenance review.
