# NORTHSTAR (A/B update & recovery for PureDarwin)

Author: Lewis James Seals Jr.  
License: MIT. Not affiliated with PureDarwin; upstream attribution is preserved.

| Component | Status |
|---|---|
| 20-byte NST1 marker library (encode/decode/CRC/transitions/dual-copy load) | WRITTEN; host tests present |
| Transaction state machine and bounded simulated boot selection | WRITTEN; host simulation only |
| Dual-copy marker persistence (unique temp, file fsync, rename, parent-directory fsync) | IMPLEMENTED; target-filesystem validation NOT RUN |
| Read-only status and rollback-check CLI | WRITTEN; CLI exit-code harness added |
| Loader-side boot selection and durable attempt recording | SPECIFIED; NOT IMPLEMENTED |
| TUF update, slot writer, health service, MAPE-K, SQLite history | NOT IMPLEMENTED (stubs/) |
| PureDarwin / QEMU x86_64 and arm64 | NOT RUN |

A Linux host build is not proof of Darwin or PureDarwin compatibility. CRC32 detects
accidental corruption; it does not authenticate marker or slot contents.

Build and run host tests with `make test`. See
[`docs/RECOVERY-ASSURANCE.md`](docs/RECOVERY-ASSURANCE.md) for persistence semantics,
failure boundaries, and acceptance gates.
