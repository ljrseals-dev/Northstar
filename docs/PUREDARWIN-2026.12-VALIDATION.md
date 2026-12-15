# PureDarwin 2026.12 Target Validation

**Target release:** PureDarwin 2026.12  
**Release commit:** `24f00589e84cc911d6961633c03e34043744c4e5`  
**Darwin kernel:** `25.5.0`  
**Status:** Test plan pinned to the signed upstream release. No PureDarwin QEMU run has been performed by this repository yet.

## Supported validation images

Use the official release assets; do not use an unverified mirror or an unstable Hydra image for acceptance.

| Target | Image | Published SHA-256 |
|---|---|---|
| x86_64 QEMU | `puredarwin-minimal-2026.12.20261212.1945.24f0058-x86_64.img.zst` | `f48cfac231e536431e8c4cfeb56b1c093390d068d7906f28e904b373483a6a86` |
| arm64 QEMU virt | `puredarwin-arm64-virt-minimal-2026.12.20261212.1945.24f0058-arm64.img.zst` | `0a1df53ee9d635df3e1fbb0398762cffcb717f9a927ad73b00082102e322ed61` |

The x86_64 minimal image is the shell-only boot target. The arm64-virt minimal image is the supported ARM64 QEMU target and boots to a shell. Do not infer ARM64 desktop readiness from this image.

Official source: [PureDarwin 2026.12 release notes](https://puredarwin.org/handbook/release-notes/2026.12.html) and [signed GitHub release](https://github.com/PureDarwin/PureDarwin/releases/tag/v2026.12).

## Verify before boot

Download the two images, their adjacent `.sha256` files, `SHA256SUMS`, `SHA256SUMS.sig`, and the release's `allowed_signers` file.

Verify the signed checksum manifest first:

```sh
ssh-keygen -Y verify -n puredarwin-release \
  -f allowed_signers -I release@puredarwin.org \
  -s SHA256SUMS.sig < SHA256SUMS

sha256sum -c --ignore-missing SHA256SUMS
```

Do not continue unless the signature verifies and both image entries report `OK`. The checksums above are recorded as a cross-check against the release page, not as a substitute for signature verification.

Unpack each image:

```sh
zstd -d puredarwin-minimal-2026.12.20261212.1945.24f0058-x86_64.img.zst \
  -o puredarwin-x86_64.img

zstd -d puredarwin-arm64-virt-minimal-2026.12.20261212.1945.24f0058-arm64.img.zst \
  -o puredarwin-arm64-virt.img
```

Keep these verified originals immutable. Boot a working copy or a disposable QEMU overlay.

## Boot using the upstream QEMU runners

The PureDarwin repository provides Nix runners that supply the expected firmware, machine settings, and device layout. Use a checkout pinned to tag `v2026.12`.

x86_64 with KVM:

```sh
PUREDARWIN_IMAGE=/path/to/puredarwin-x86_64.img nix run .#kvm
```

x86_64 without KVM:

```sh
PUREDARWIN_IMAGE=/path/to/puredarwin-x86_64.img nix run .#vm
```

ARM64 QEMU virt:

```sh
PUREDARWIN_IMAGE=/path/to/puredarwin-arm64-virt.img nix run .#arm64-virt
```

The upstream runner documentation describes its CPU, firmware, serial console, and networking choices. Keep the upstream runner configuration instead of inventing a separate QEMU command line for acceptance.

## NORTHSTAR provider acceptance

Perform these checks independently on both guest architectures. A successful macOS CI run is not a substitute.

1. Record the QEMU runner, machine type, CPU model, RAM, image filename, and verified SHA-256.
2. At the guest shell, capture:
   ```sh
   uname -srm
   sysctl kern.osproductversion
   sysctl hw.ncpu
   sysctl hw.memsize
   ```
3. Build the NORTHSTAR native sources for the guest architecture using a compiler/toolchain available in that PureDarwin environment. Do not copy the macOS ARM64 CI executable into an x86_64 guest.
4. Run `northstar-system-status --json`. Require `state=connected`, `platform=darwin`, and the expected guest architecture/kernel values.
5. Install the LaunchAgent template only after substituting its immutable executable path and validating it with `plutil -lint`.
6. Bootstrap the per-user service and run `northstar-system-status-ipc`. Require a valid connected JSON response and record the launchd domain and service label.
7. Confirm that a non-Darwin build still reports `unsupported`.
8. Record logs and hashes. Do not enable update, rollback, repair, shutdown, restart, or other privileged operations during this provider test.

## Acceptance record

| Target | Image signature/hash | Boot | Provider | launchd/Mach IPC |
|---|---|---|---|---|
| x86_64 QEMU | NOT RUN | NOT RUN | NOT RUN | NOT RUN |
| arm64-virt QEMU | NOT RUN | NOT RUN | NOT RUN | NOT RUN |

The only completed integration smoke test so far is on the GitHub macOS 15 ARM64 runner. It built the service and completed a per-user launchd/Mach IPC round-trip on macOS 15. That result validates the macOS host implementation path, not the PureDarwin guest.

## Boundary

This runbook uses PureDarwin's published release and its documented runner. It does not modify the PureDarwin repository, repackage its image, or claim that NORTHSTAR is already installed into PureDarwin.
