# Persist-before-handoff boot policy

**Status: host-testable policy code added; loader integration and firmware execution NOT RUN.**

## Source and scope

The policy layer is implemented in:

- `include/northstar/loader_policy.h`
- `src/loader_policy.c`
- `ns_marker_store_load_best()` in `src/efi_storage.c`

It uses the existing `ns_boot_select()` state machine and EFI storage callback seam. It does not contain GNU-EFI headers, select an ESP, discover a root volume, choose a kernel path, or modify xnu-loader.

## Contract

`ns_loader_prepare_boot()`:

1. Reads both marker copies through the storage callbacks.
2. Selects the highest valid sequence. A missing/corrupt copy is tolerated only when the other copy is valid; real I/O errors fail closed. Equal-sequence copies with different bytes are rejected.
3. Runs the existing `ns_boot_select()` state transition.
4. If that changes the marker, increments the sequence and calls `ns_marker_store_update()`.
5. Returns the selected slot and updated marker only after the storage layer reports successful flush, close, reopen, and byte-for-byte read-back verification.

For PENDING/PROBATION, this means the attempt increment is persisted before the candidate slot is returned. When the attempt limit is already exhausted, the ROLLING_BACK marker is persisted before the confirmed active slot is returned. Any storage error leaves both output values untouched; the caller must not hand off to a candidate.

## Deliberate limitations

- STABLE, STAGING, and ROLLING_BACK decisions do not need a new marker write in this function.
- COMMITTING retains the existing behavior: it selects the candidate without incrementing attempts. The COMMITTING crash window / third-strike policy remains OPEN and is not silently decided here.
- If neither marker copy is valid, the function returns `NS_ERR_NONE`; it does not invent a bootstrap marker or choose a default slot.
- The storage API's successful read-back is not proof of FAT metadata atomicity or physical power-loss durability.
- Slot A/B still has no mapping to a GPT partition, filesystem volume, root device, kernel file, or boot arguments.
- This code has not been linked into the pinned xnu-loader build or invoked by firmware.

## Pinned xnu-loader integration observations

The PureDarwin 2026.12 lockfile selects xnu-loader commit
`d23c9640629dbe93294ca8fa6e6ed213214dc212`.

At that source revision:

- `app_open_self_volume()` opens the Simple File System volume belonging to the loaded EFI image.
- `efi_main()` calls `read_boot_args()`, then `read_kernel()`, `place_kernel()`, `prepare_handoff()`, and `leave_firmware()`.
- `read_kernel()` currently searches for `\\EFI\\BOOT\\kernel` through `file_read_all_from_any_volume()`, with a TFTP fallback.
- `leave_firmware()` calls `exit_boot_services_retry()`; after successful ExitBootServices, the loader's own source says not to use firmware services.

These observations identify possible insertion phases, not an approved integration patch. A real integration still needs an explicit marker-volume policy, slot-to-volume/root mapping, per-slot kernel/boot-args mapping, and a fail-closed rule connecting durable attempt persistence to the exact kernel handoff.

## Host test coverage

The host fake-storage test exercises:

- loading the highest valid marker;
- candidate attempt 1 and attempt 2 persisted before the candidate slot is returned;
- exhaustion persisting ROLLING_BACK before returning the active slot;
- persistence failure returning an error without modifying the caller's output slot or marker.

These tests establish policy behavior against a fake callback implementation only. They are not EFI protocol, FAT, OVMF, or PureDarwin tests.
