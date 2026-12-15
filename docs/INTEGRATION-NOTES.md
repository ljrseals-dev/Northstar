# Integration notes

## First repository pass

Before modifying upstream code, capture:
- repository URL, default branch, development branch, exact base commit;
- `git status` and working-tree cleanliness;
- actual x86_64 and arm64 image partition layouts;
- existing boot selector, boot argument, root mount, and root-remount behavior;
- exact Nix derivations and QEMU launch commands for both architectures.

## First engineering increment

M1 should be limited to documenting and testing boot-selection state and fallback. Do not add network update logic, automatic repair, or writes to the active system slot in the first increment.

## Required evidence per increment

Record branch, base SHA, head SHA, changed paths, exact build command/output, exact test command/output, QEMU firmware and machine type, image SHA-256, and fault-injection result. Mark anything not executed as `NOT RUN`. Do not merge with failing or missing required CI.

## Architecture-specific gate

Do not assume that x86_64 xnu-loader behavior transfers to arm64. Validate the arm64 AAVMF boot path and its root/ramdisk layout independently.
