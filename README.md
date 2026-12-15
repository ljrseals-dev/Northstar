# NORTHSTAR (A/B update & recovery for PureDarwin) — baseline skeleton
Not affiliated with PureDarwin; preserves upstream attribution. Author: Lewis James Seals Jr.

| Component | Status |
|---|---|
| boot_state marker lib (encode/decode/CRC/transitions/load_best) | WRITTEN, host-tested (Linux) |
| `northstar status`, `northstar rollback --check` (read-only) | WRITTEN, host-tested (Linux) |
| Transaction logic: begin/activate, loader boot_select w/ bounded attempts, two-boot probation, finalize, dual-copy atomic save | WRITTEN, host-tested incl. 20k-run fuzz (simulation only, not real boot) |
| Boot selection / bounded attempts | INSUFFICIENT EVIDENCE (see docs/BOOT-INTEGRATION.md) |
| TUF update, slot writer, transactions, health, MAPE-K, SQLite | NOT IMPLEMENTED (stubs/) |
| PureDarwin / QEMU (x86_64, arm64) | NOT RUN |
A Linux build is not proof of Darwin compatibility.
Build/test: `make test`
