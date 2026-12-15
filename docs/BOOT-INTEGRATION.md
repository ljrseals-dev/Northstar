# Boot integration — open questions (all INSUFFICIENT EVIDENCE)
Pinned upstream: PureDarwin v2026.12 (commit 24f0058…, per earlier baseline; re-verify).
Must be measured on QEMU x86_64 and arm64 before M1:
1. Can xnu-loader read a marker file on the ESP, or a UEFI variable? (no loader change assumed)
2. UEFI variable persistence, capacity, atomicity under power loss in QEMU/OVMF.
3. Root volume discovery: how to select slot A vs B root.
4. Secure Boot covers loader only; kernel collection/boot args trust is unestablished.
Userspace cannot recover a kernel that never reaches launchd; bounded attempts must live in the loader/firmware.
