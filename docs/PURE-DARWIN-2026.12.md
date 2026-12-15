# PureDarwin 2026.12 target pin and measurement procedure

## Pinned source

- Project: PureDarwin
- Release: 2026.12
- Commit: `24f00589e84cc911d6961633c03e34043744c4e5`
- Intended test targets: x86_64 QEMU and arm64 QEMU virt
- Status: DOCUMENTED NOT EXECUTED

Before each run, verify the checkout resolves to the pinned commit:

```sh
git clone https://github.com/PureDarwin/PureDarwin.git
cd PureDarwin
git checkout --detach 24f00589e84cc911d6961633c03e34043744c4e5
git rev-parse HEAD
nix flake show
```

Do not substitute current `main` for the pinned release.

## Documented Nix outputs relevant to this work

The PureDarwin handbook documents these outputs:

- x86_64: `.#kernel.kernel`, `.#kernel.kexts`, `.#kc.default`,
  `.#image-minimal`, `.#image-wayland`, `.#vm`, `.#kvm`.
- arm64 virt: `.#image-arm64-virt-minimal`.
- General component examples: `.#pd.x86_64.libSystem`,
  `.#pd.x86_64.zsh`, `.#pd.arm64.zsh`.
- The handbook's targets page lists arm64 QEMU virt as a supported target.

The arm64 runner attribute must be confirmed from the pinned checkout's
`nix flake show` before invocation; do not infer an output name from another
architecture or from the current unpinned tree.

## Intended x86_64 procedure (commands, not results)

From the pinned PureDarwin checkout:

```sh
nix build .#image-minimal
nix run .#vm
```

Where KVM is available, the documented alternative is:

```sh
nix run .#kvm
```

For NORTHSTAR measurement, use a disposable copy of the generated image and a
disposable ESP/OVMF variable store. Do not point experiments at a host boot disk.

## Intended arm64 QEMU virt procedure (commands, not results)

From the pinned checkout:

```sh
nix build .#image-arm64-virt-minimal
nix flake show
```

Then identify the arm64 virt runner from that pinned flake's displayed outputs and
record its exact invocation before running it. Do not claim the arm64 image has
booted merely because it built.

## NORTHSTAR measurement checklist

- [ ] Record `git rev-parse HEAD`, `nix flake metadata --json`, Nix version,
      QEMU version, OVMF firmware build/hash, and host OS.
- [ ] Record exact image and ESP hashes before the experiment.
- [ ] Boot an unmodified disposable baseline and save serial output.
- [ ] Inspect pinned xnu-loader source for ESP file access and UEFI variable APIs.
- [ ] Establish whether marker read is possible before kernel handoff.
- [ ] Test variable capacity/attributes and controlled VM-reset interruption only
      in disposable OVMF state.
- [ ] Test ESP file create/write/rename/read behavior on a disposable image; do not
      equate observed rename behavior with guaranteed power-loss atomicity.
- [ ] Record root discovery and root selection evidence without changing it.
- [ ] Repeat separately for x86_64 and arm64 virt where the firmware/loader path exists.
- [ ] Publish logs, exact commands, hashes, source references, and limitations.

## Acceptance record template

For each experiment record: date/time, architecture, pinned source commit, flake
lock hash, QEMU and OVMF versions, runner command, image/ESP hashes, test stimulus,
serial log, observed result, failure behavior, and reviewer. Until these records exist,
all boot integration results remain NOT RUN / INSUFFICIENT EVIDENCE.

## Upstream references

- [PureDarwin Getting Started](https://puredarwin.org/handbook/getting-started.html)
- [PureDarwin Targets](https://puredarwin.org/handbook/targets.html)
- [PureDarwin x86_64](https://puredarwin.org/handbook/targets/x86_64.html)
- [PureDarwin xnu-loader](https://github.com/PureDarwin/xnu-loader)
