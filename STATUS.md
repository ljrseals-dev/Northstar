# NORTHSTAR status

This file reports evidence, not aspirations. “VERIFIED” is scoped to the exact evidence named.

| Component | Status | Evidence / boundary |
|---|---|---|
| NST1 marker encode/decode, CRC and range validation | DOCUMENTED NOT EXECUTED | Host tests only; codec source isolated in `src/marker_codec.c`; freestanding compile target added but NOT RUN. |
| Dual-copy highest-valid-sequence selection | DOCUMENTED NOT EXECUTED | Existing host test sources; no ESP/UEFI storage semantics established. |
| Transaction state machine | DOCUMENTED NOT EXECUTED | Host transaction/fuzz simulation; not a bootloader or real boot test. |
| Status / rollback-check CLI | DOCUMENTED NOT EXECUTED | CLI harness source exists; target-platform execution not established. |
| POSIX marker persistence | DOCUMENTED NOT EXECUTED | File write/fsync/rename/parent-directory-fsync contract; target filesystem behavior not validated. |
| GNU-EFI `EFI_FILE_PROTOCOL` storage adapter | DOCUMENTED NOT EXECUTED | Isolated callback binding and bounded path validator; x86_64 syntax check only, no firmware run or durability test. |
| Persist-before-handoff boot policy | DOCUMENTED NOT EXECUTED | Host-testable orchestration now loads the highest valid marker and persists candidate attempts / rollback before returning a slot; no loader integration or firmware run. |
| ESP/FAT marker storage | INSUFFICIENT EVIDENCE | No measured atomicity or durability contract. |
| UEFI variable marker storage | INSUFFICIENT EVIDENCE | No OVMF power-loss, capacity, or atomicity measurements. |
| xnu-loader marker read / durable attempt update | NOT IMPLEMENTED | Requires upstream interface study and QEMU measurements. |
| Root-volume A/B selection | INSUFFICIENT EVIDENCE | No verified slot discovery or root selection interface. |
| TUF client / slot writer / health service / MAPE-K / SQLite history | NOT IMPLEMENTED | See `stubs/README.md`. |
| PureDarwin 2026.12 x86_64 integration | DOCUMENTED NOT EXECUTED | Procedure in `docs/PURE-DARWIN-2026.12.md`. |
| PureDarwin 2026.12 arm64 QEMU integration | DOCUMENTED NOT EXECUTED | Procedure in `docs/PURE-DARWIN-2026.12.md`. |
| Secure Boot trust for kernel collection and boot arguments | INSUFFICIENT EVIDENCE | Loader-only trust must not be generalized to all boot artifacts. |

## Required interpretation

The marker library and CLI are host-side components. Their host tests do not establish
compatibility with PureDarwin, the ESP, UEFI variables, or any bootloader. No NORTHSTAR
boot-chain integration is claimed.

A Linux host build is not proof of Darwin compatibility. Transaction fuzzing is a
simulation, not a boot test. A status may be upgraded only with reproducible evidence
from the pinned target and recorded commands, environment, outputs, and commit.
