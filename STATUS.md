# NORTHSTAR status

This file reports evidence, not aspirations. “VERIFIED” is scoped to the exact evidence named.

Latest tested PR merge-ref commit: `079b72bcdca498ae4f3579a5b4d54fe3e9cb4b62` (PR #12 branch head `2f61dc7d1e47d99c4df5c41594f4474d4de6fdf5` merged virtually with base `567eebd242aa95a732084a532c00ace47bc05183`).

| Component | Status | Evidence / boundary |
|---|---|---|
| NST1 marker encode/decode, CRC and range validation | VERIFIED (host-only) | `test_boot_state` passed in NORTHSTAR host tests run #76 on Ubuntu at the latest merge ref; run #73 also passed on Ubuntu and macOS at earlier tested merge ref `9543247a29506bfb07a56188ad385915a3010ff3`. Full `make clean`, `make all`, and `make test` passed in host build run #4 on Ubuntu at the latest merge ref. No PureDarwin or EFI runtime claim. |
| Dual-copy highest-valid-sequence selection | VERIFIED (host-only) | `test_boot_state` and `test_txn` passed in host tests run #76 on Ubuntu; run #73 passed on Ubuntu and macOS. Host build run #4 passed `make clean`, `make all`, and `make test` on Ubuntu at the latest merge ref. ESP/UEFI semantics remain unverified. |
| Transaction state machine | VERIFIED (host simulation) | `test_txn` passed, including its deterministic 20,000-iteration state-machine exercise, in host tests run #76 on Ubuntu; run #73 passed on Ubuntu and macOS. Host build run #4 passed on Ubuntu at the latest merge ref. This is not a bootloader or real boot test. |
| Status / rollback-check CLI | VERIFIED (host-only) | `test_cli` exit-code assertions passed in host tests run #76 on Ubuntu; run #73 passed on Ubuntu and macOS. Host build run #4 passed on Ubuntu at the latest merge ref. Target-platform execution is not established. |
| POSIX marker persistence | VERIFIED (Linux/macOS host-only) | `test_txn` save/load and torn-newer-copy fallback assertions passed in host tests run #76 on Ubuntu and run #73 on Ubuntu and macOS. Host build run #4 passed `make clean`, `make all`, and `make test` on Ubuntu at the latest merge ref. This does not establish ESP/FAT durability. |
| GNU-EFI `EFI_FILE_PROTOCOL` storage adapter | VERIFIED (x86_64 syntax-only) | Pinned GNU-EFI 4.0.2 x86_64 syntax check passed in workflow run #59 at the latest merge ref. No EFI link, firmware run, or durability test. |
| Persist-before-handoff boot policy | VERIFIED (fake-storage host test) | `test_efi_storage` candidate-attempt persistence, rollback persistence, and fail-closed output assertions passed in host tests run #76 on Ubuntu and run #73 on Ubuntu and macOS. Host build run #4 passed on Ubuntu at the latest merge ref. No loader integration or firmware run. |
| ESP/FAT marker storage | INSUFFICIENT EVIDENCE | No measured atomicity or durability contract. |
| UEFI variable marker storage | INSUFFICIENT EVIDENCE | No OVMF power-loss, capacity, or atomicity measurements. |
| xnu-loader marker read / durable attempt update | NOT IMPLEMENTED | Requires upstream interface study and QEMU measurements. |
| Root-volume A/B selection | INSUFFICIENT EVIDENCE | No verified slot discovery or root selection interface. |
| TUF client / slot writer / health service / MAPE-K / SQLite history | NOT IMPLEMENTED | See `stubs/README.md`. |
| PureDarwin 2026.12 x86_64 integration | DOCUMENTED NOT EXECUTED | Procedure in `docs/PURE-DARWIN-2026.12.md`. |
| PureDarwin 2026.12 arm64 QEMU integration | DOCUMENTED NOT EXECUTED | Procedure in `docs/PURE-DARWIN-2026.12.md`. |
| Secure Boot trust for kernel collection and boot arguments | INSUFFICIENT EVIDENCE | Loader-only trust must not be generalized to all boot artifacts. |

## Required interpretation

The marker library and CLI are host-side components. The recorded Ubuntu/macOS CI runs
verify only those host environments. They do not establish compatibility with
PureDarwin, the ESP, UEFI variables, or any bootloader. No NORTHSTAR boot-chain
integration is claimed.

A Linux or macOS host build is not proof of PureDarwin compatibility. Transaction
fuzzing is a simulation, not a boot test. EFI syntax compilation is not EFI linking or
firmware execution. A status may be upgraded only with reproducible evidence from the
relevant pinned target and recorded commands, environment, outputs, and commit.
