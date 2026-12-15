# Boot integration — open questions

**Status: INSUFFICIENT EVIDENCE. No NORTHSTAR boot-chain integration is implemented or claimed.**

Pinned upstream: PureDarwin 2026.12 commit
`24f00589e84cc911d6961633c03e34043744c4e5`. The exact source checkout and xnu-loader
revision used for each measurement must be recorded.

## Marker path placeholders

The `pa` and `pb` arguments accepted by `ns_marker_load_best(pa, pb, &m)` and
`ns_marker_save(pa, pb, &m)` are host/POSIX file-path parameters only. They are
**placeholders**, not a defined PureDarwin boot-time path convention. No path under
`/var` is assumed or suitable for a pre-launchd loader.

Two candidate persistence locations require measurement:

1. **ESP file (FAT filesystem).** PureDarwin's documented xnu-loader reads boot
   artifacts from a FAT volume/ESP on relevant UEFI paths. This makes an ESP marker
   file a plausible experiment, but it does not establish that the current loader
   exposes a safe read/write API, that the ESP is writable at the required stage,
   or that FAT rename/fsync operations are atomic or durable. Do not reuse the
   POSIX `ns_marker_save` implementation as proof of FAT safety.
2. **UEFI variable.** Firmware variables may offer a firmware-managed persistence
   mechanism, but capacity, attributes, access policy, runtime availability,
   update atomicity, and power-loss behavior under OVMF are unmeasured. The existing
   20-byte marker format does not itself solve those platform semantics.

Neither option is selected. Do not write to either location on a real machine.

## Measurements required (QEMU/OVMF)

1. Determine whether the pinned xnu-loader can read a marker file from the ESP before
   kernel handoff, and identify the exact source/API and boot phase.
2. Determine whether the loader can read and update a UEFI variable at that phase.
   Measure capacity, attributes, error handling, and behavior under forced VM reset
   during updates. A VM reset is a test stimulus, not proof of physical power-loss
   behavior.
3. Establish root-volume discovery and how an A/B root could be selected without
   changing current boot behavior.
4. Establish which boot artifacts are authenticated. CRC32 detects accidental
   corruption; it is not authentication. Do not assume Secure Boot of a loader
   authenticates the kernel collection, boot arguments, marker, or root volume.

Record source commit, Nix flake lock, QEMU/OVMF versions, machine configuration,
disk/ESP layout, exact commands, serial logs, hashes, and observed outcomes.

## State-machine questions

- **COMMITTING crash window:** after two successful health reports but before durable
  finalization, a reboot may encounter COMMITTING. The current simulation selects the
  candidate without incrementing attempts. A later candidate failure has no defined
  third-strike rollback path. This is an OPEN DESIGN QUESTION, not a settled guarantee.
- **Attempt durability:** any loader implementation must persist an attempt update
  before transferring control to the candidate. If persistence fails, candidate
  handoff must not proceed.
- **Single writer:** current marker persistence assumes one serialized writer.
  No concurrent-writer lock or compare-and-swap protocol is implemented.

## Non-goals of this document

This is a measurement plan, not an implementation. It does not modify xnu-loader,
firmware variables, boot arguments, ESP contents, root-volume selection, or system
partitions. Userspace cannot recover a kernel that never reaches launchd.
