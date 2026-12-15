# NORTHSTAR — research and host-side A/B recovery prototype

Author: Lewis James Seals Jr.  
Project license: MIT (see [LICENSE](LICENSE)).  
NORTHSTAR is an independent project and is not affiliated with or endorsed by PureDarwin.

## Current evidence-based status

See [STATUS.md](STATUS.md) first. It distinguishes host-only verification, simulation,
documented-but-unexecuted procedures, insufficient evidence, and unimplemented work.

| Component | Status |
|---|---|
| NST1 marker encode/decode/CRC and dual-copy selection | Host-side tests; portable codec separated from host file I/O |
| Transaction state machine | Host simulation only |
| POSIX dual-copy persistence | Implemented in prototype; target filesystem semantics NOT RUN |
| Status / rollback-check CLI | Host-side component; not a boot-chain component |
| Loader-side marker access and durable attempt recording | NOT IMPLEMENTED |
| ESP/FAT or UEFI-variable persistence | INSUFFICIENT EVIDENCE |
| TUF client, slot writer, health service, MAPE-K, SQLite history | NOT IMPLEMENTED (see [stubs/README.md](stubs/README.md)) |
| PureDarwin x86_64 and arm64 QEMU integration | NOT RUN |

**The marker library and CLI are host-side components. Their host tests do not establish
compatibility with PureDarwin, the ESP, UEFI variables, or any bootloader. No NORTHSTAR
boot-chain integration is claimed.**

A Linux host build is not proof of Darwin or PureDarwin compatibility. Transaction
fuzzing is simulation only. CRC32 detects accidental corruption; it does not authenticate
marker or slot contents.

## Build and test

`make test` runs the repository's host-side tests. `make all` also includes a
freestanding compile check for the isolated marker codec; this is a compiler-boundary
check only, not an EFI build or boot test. Results must always be labeled with the
actual host platform and exact commit. See [CONTRIBUTING.md](CONTRIBUTING.md).

## Engineering documents

- [Status and evidence ledger](STATUS.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Recovery assurance](docs/RECOVERY-ASSURANCE.md)
- [Boot integration questions](docs/BOOT-INTEGRATION.md)
- [UEFI loader integration contract](docs/UEFI-LOADER-INTEGRATION.md)
- [Pinned xnu-loader source review](docs/XNU-LOADER-PINNED-SOURCE-REVIEW.md)
- [PureDarwin 2026.12 pinned procedure](docs/PURE-DARWIN-2026.12.md)
- [Contributing and test-claim rules](CONTRIBUTING.md)

## Upstream attribution

PureDarwin and its components remain the work of their respective authors and are
distributed under their own terms. NORTHSTAR is not part of PureDarwin. No upstream
PureDarwin source is relicensed by this repository's MIT license. Consult the
[PureDarwin credits](https://puredarwin.org/handbook/credits.html) and each upstream
component's license before redistributing or modifying upstream material.
