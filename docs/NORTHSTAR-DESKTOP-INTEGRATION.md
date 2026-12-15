# NORTHSTAR Desktop and Control Center Integration

**Destination:** `ljrseals-dev/Northstar`  
**Integration branch:** `integration/northstar-desktop-control-center`  
**Source:** `ljrseals-dev/research`, merged PR #4, source commit `c63dc6337809d6d09fd36d1fa66fc89e3da9461d`  
**Status:** Browser interface port; native adapters NOT IMPLEMENTED.

## Scope

This increment ports the NORTHSTAR Desktop browser interface into this repository as a self-contained, dependency-free preview under `desktop/`. It preserves the source milestone's visible interface concepts:

- NORTHSTAR Control Center and About panel;
- Overview and workspace navigation;
- Applications, Development, Media Studio, Games, System Monitor, Security, and 5-Senses AI views;
- local preview pause/resume state;
- explicit adapter availability labels and non-operational system actions.

The source PR was a browser UI milestone only. Its own verification record marked build, typecheck, lint, tests, and PureDarwin QEMU tests NOT RUN. This port does not convert those claims into verified native functionality.

## Safety and capability boundary

- The interface is a static browser preview. It does not detect or query the host OS.
- Pause/resume changes only in-page preview state.
- Shutdown and restart remain disabled.
- No disk, boot, update, rollback, package, privilege, network, telemetry, or power operation is invoked.
- System, security, app catalog, and AI panels identify themselves as preview or unavailable until a separately reviewed native provider exists.
- PureDarwin remains the OS foundation; NORTHSTAR is the desktop/workspace layer.
- x86_64 and arm64 remain separate validation targets. A browser preview provides no architecture evidence.

## Native adapter contracts still required

Before enabling controls, specify and test narrow provider interfaces for:

1. system identity and health status;
2. session/window state and notifications;
3. application catalog and package provenance;
4. update metadata, signature/freshness verification, staging and slot state;
5. boot selection, bounded attempts, commit and rollback;
6. power/session actions with explicit user confirmation;
7. diagnostic collection with privacy and redaction policy.

Every provider must expose explicit states such as `connected`, `unavailable`, `unsupported`, and `simulated`. UI state must never be used as evidence of host state.

## Verification record

| Check | Result |
|---|---|
| Source provenance | Verified against merged research PR #4 and commit above |
| Static interface implementation | Written |
| Browser build / typecheck / lint | NOT RUN |
| Browser interaction tests | NOT RUN |
| Native Darwin adapters | NOT IMPLEMENTED |
| PureDarwin x86_64 build / QEMU boot | NOT RUN |
| PureDarwin arm64-virt build / QEMU boot | NOT RUN |
| Installer, disk writes, A/B update, rollback | NOT IMPLEMENTED by this UI port |

## Rollback

Revert the integration commits on this branch or close the pull request. Do not rewrite history, force-push, or alter `main` directly.
