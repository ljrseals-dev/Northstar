# Pinned xnu-loader source review

**Status: source review only. No NORTHSTAR EFI adapter, loader patch, or boot-chain integration is implemented.**

## Pinned upstream revision

Repository: [PureDarwin/xnu-loader](https://github.com/PureDarwin/xnu-loader)

Reviewed commit: `8295cd89c184785896d007d0554b398d22d8e32f`  
Commit date: 2026-08-17  
Reviewed files: `include/app.h`, `src/app.c`, `include/fileio.h`, `src/fileio.c`, `src/main.c`, and `CMakeLists.txt`.

This pin replaces the earlier mutable-`main` reference for the observations below. A later upstream revision must be reviewed again before integration.

## Confirmed interfaces and execution order

### Volume discovery

`app_open_self_volume(ctx, &root)` obtains the loaded-image protocol, follows its `DeviceHandle` to `EFI_SIMPLE_FILE_SYSTEM_PROTOCOL`, and calls `OpenVolume`. This selects the volume from which the EFI image was loaded.

`file_read_all_from_any_volume(...)` instead enumerates handles supporting `EFI_SIMPLE_FILE_SYSTEM_PROTOCOL`, opens each volume, and tries the supplied path. It returns the handle on which a read succeeds when `out_handle` is supplied.

### File operations actually implemented

`file_open(root, path, mode, attrs, out_file)` forwards the caller's mode to `EFI_FILE_PROTOCOL.Open`.

`file_read_all(...)` opens with `EFI_FILE_MODE_READ`, queries the file size, allocates a buffer through the loader's Boot Services wrapper, calls `EFI_FILE_PROTOCOL.Read` once with the requested size, returns the reported byte count, and closes the file.

The helper does **not** expose a marker writer, complete-write loop, explicit `Flush` helper, read-back transaction, or atomic replacement operation. The single-read implementation also means callers must not silently assume that every requested byte was read; a future marker adapter must check the returned size and reject incomplete marker data.

The UEFI file protocol itself has write/flush capabilities, and `file_open` accepts a mode argument, but that is not evidence that this project has implemented or validated a safe write path. Do not infer FAT durability or POSIX rename/fsync semantics from the presence of those protocol methods.

### Pre-ExitBootServices boundary

At this pinned revision, `src/main.c` reads `\\EFI\\BOOT\\kernel` and later reads `\\EFI\\BOOT\\boot-args.txt` before calling `exit_boot_services_retry(...)`. The source then performs the kernel handoff after ExitBootServices.

The loader's `AppContext` stores both Boot Services and Runtime Services pointers. Their presence in the context is not proof that NORTHSTAR marker operations use UEFI variables or that a variable update is durable.

Any filesystem-backed marker decision and attempt persistence must be completed while the relevant EFI filesystem and Boot Services interfaces remain available. No filesystem call may be placed after successful ExitBootServices.

## Integration conclusions

1. The pinned loader offers a pre-handoff read integration point.
2. No existing NORTHSTAR marker storage adapter exists in the inspected loader source.
3. No complete marker write/flush/read-back transaction is implemented by the inspected file helper layer.
4. A future adapter must check exact byte counts, EFI status values, close results, and read-back equality; a partial or ambiguous persistence result must prevent candidate handoff.
5. The storage medium remains undecided. ESP/FAT write behavior and UEFI-variable behavior require separate measured prototypes and fault-injection tests.
6. The shared NST1 codec is a candidate serialization component only. Its freestanding compile target does not establish GNU-EFI ABI compatibility or EFI runtime safety.
7. The upstream xnu-loader repository is not modified by NORTHSTAR.

## Required next engineering increment

Before implementing the adapter:

- Pin the exact PureDarwin source revision and Nix lock used by the target image alongside this xnu-loader commit.
- Confirm the actual GNU-EFI headers/toolchain and target architectures.
- Add an EFI-specific adapter behind an isolated interface; do not import the POSIX file persistence implementation.
- Define the marker path and copy-selection policy without assuming the loader's any-volume search is an appropriate security boundary.
- Implement and test complete read/write/flush/close/read-back behavior, with injected failure at each operation.
- Demonstrate on disposable QEMU/OVMF media that candidate handoff is impossible after any uncertain attempt-persistence result.
- Capture exact build commands, compiler/toolchain versions, serial output, ESP hashes, and firmware-variable state.

Until those steps are completed, loader integration remains **NOT IMPLEMENTED / INSUFFICIENT EVIDENCE**. The source review is not a boot test or a durability claim.
