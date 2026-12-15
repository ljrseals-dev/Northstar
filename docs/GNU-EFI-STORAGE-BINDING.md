# GNU-EFI storage binding

**Status: adapter source added; target compilation and firmware execution NOT RUN. This is not loader integration or a durability claim.**

## Reproducible source pins inspected

- PureDarwin source revision: `24f00589e84cc911d6961633c03e34043744c4e5`.
- Its `flake.lock` selects PureDarwin/xnu-loader revision
  `d23c9640629dbe93294ca8fa6e6ed213214dc212`.
- That xnu-loader revision's own `flake.lock` selects nixpkgs
  `418468ac9527e799809c900eda37cbff999199b6`.
- That nixpkgs revision packages GNU-EFI `4.0.2` from
  `ncroxon/gnu-efi`, tag `4.0.2`, resolved to commit
  `1fee8ab566ce91b9cbab9f2c85db96566d79063b`, with the package hash
  `sha256-oIj0aNY4xU5OcO69TTjh5FcWzzkFd6jbenwzVvTXjqo=`.

The older xnu-loader source review at `8295cd89c184785896d007d0554b398d22d8e32f`
is not the loader revision selected by the PureDarwin lockfile above. It remains
historical review material and must not be treated as the current target pin.

## Adapter contract

`src/gnu_efi_storage.c` implements the existing `ns_storage_ops` callback
seam using GNU-EFI 4.x `EFI_FILE_PROTOCOL` calls:

- The caller supplies an already-open root directory as the transaction
  context. This binding does not discover a volume.
- Paths are absolute ASCII UEFI paths relative to that root, limited to 255
  characters and converted to `CHAR16` without allocation. Empty components,
  trailing separators, `.` / `..` components, control characters, non-ASCII
  bytes, and forward slashes are rejected. Host tests cover the exact maximum
  accepted length and the first rejected length.
- `EFI_NOT_FOUND` from read-open is normalized to
  `NS_STORAGE_NOT_FOUND`; other EFI statuses are returned at native width.
- Write-open uses READ | WRITE | CREATE, retrieves the current
  `EFI_FILE_INFO` with `GetInfo()`, preserves its filename and attributes, then
  calls `SetInfo()` with `EFI_FILE_INFO.FileSize = 0`; CREATE by itself does
  not truncate an existing marker file. The returned variable-length filename
  is bounds-checked and required to contain a UTF-16 terminator before it is
  passed back to `SetInfo()`.
- Read/write return the firmware-reported byte count. The transaction core
  remains responsible for complete-transfer loops and rejecting short/zero
  progress.
- Flush and close propagate their EFI status values.

The parent directory must already exist. No directory creation, rename, atomic
replacement, UEFI-variable operations, or volume selection are implemented.
The binding must only be called before successful `ExitBootServices`.

## Critical integration constraint

This adapter is an isolated NORTHSTAR module. It has not been added to the
upstream xnu-loader build or its source tree. The caller still needs to select
the correct ESP/root, define two marker paths, load and validate the current
marker, and ensure candidate handoff is impossible unless attempt persistence
returns `NS_OK`.

## Verification still required

- GitHub Actions syntax-check against GNU-EFI 4.0.2 is added for x86_64.
- Host tests exercise bounded path conversion, including maximum-length,
  overlength, empty-component, trailing-separator, and dot-segment cases.
- Compile and link this source in the exact pinned xnu-loader build environment
  for x86_64 and aarch64.
- Exercise short I/O, open/create, SetInfo truncation, Flush, Close, and
  read-back behavior with an EFI protocol fake or disposable firmware image.
- Run QEMU/OVMF tests on disposable ESP media, including reset/fault injection.
- Record exact commands, tool versions, serial logs, and before/after ESP hashes.

UEFI `Flush()` reports that modified file data was flushed to a device; it does
not prove that FAT metadata or physical media survive power loss. A successful
read-back is a transaction check, not proof of atomicity or durability.
