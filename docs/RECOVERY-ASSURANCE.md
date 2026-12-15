# NORTHSTAR Recovery Assurance v1

Status: implementation contract and host-test increment. This document does not claim
loader integration, firmware persistence, or PureDarwin boot validation.

## Scope

This increment hardens the existing dual-copy marker writer and adds CLI exit-code
coverage. It does not implement a slot writer, TUF client, bootloader, health daemon,
or automatic repair mechanism.

## Marker persistence contract

The marker remains a fixed 20-byte NST1 record. The two marker paths must reside on
the same filesystem and must be writable by the single NORTHSTAR transaction writer.

A successful `ns_marker_save(A, B, marker)` means:

1. Both existing copies are read and independently validated. Missing or invalid
   copies have sequence -1.
2. The older/invalid copy is selected; the other copy is left untouched.
3. A unique temporary file is created in the target directory with restrictive
   permissions. The complete encoded record is written, the file is fsynced, and
   the descriptor is closed.
4. The temporary file is renamed over the selected copy.
5. The containing directory is fsynced before success is reported.

A failure before rename leaves the selected marker path unchanged (a temporary file
may be removed during error cleanup). A failure after rename but during directory
fsync is an **indeterminate durability result**: the new file may be visible, but
durability across sudden power loss is not confirmed. The caller MUST reload both
copies and reconcile by sequence before retrying; it must not blindly replay a
transaction transition.

Sequence numbers are monotonic within the 32-bit format. Saving refuses with
`NS_ERR_RANGE` at UINT32_MAX rather than wrapping to zero.

### Concurrency boundary

The current API is single-writer. It does not lock the two marker paths or perform
compare-and-swap against a previously loaded sequence. Two concurrent writers can
select the same older copy and race. The caller must serialize writers until an
explicit lock/lease protocol is designed and tested.

Temporary files use a unique `.tmp.XXXXXX` suffix. A leftover temporary file is
not a valid marker and is never considered by `ns_marker_load_best`; cleanup of
orphaned temporary files is operational housekeeping, not recovery authority.

## State persistence ordering

Every state mutation that influences the next boot must be persisted before the
loader or userspace proceeds to the dependent action:

- STAGING: persist candidate identity before writing candidate contents.
- PENDING: persist bounded attempt policy before allowing candidate selection.
- PENDING/PROBATION: persist the incremented attempt count before transferring control
  to the candidate.
- ROLLING_BACK: persist rollback state before selecting the active slot.
- COMMITTING: persist only after the required health evidence has been recorded.
- STABLE commit: persist the new active slot and candidate=active together.

The current pure function `ns_boot_select` mutates the in-memory marker. A real loader
adapter must persist that mutation successfully before booting the returned candidate.
If persistence fails, it must select the last known-good active slot and report a
recovery error; it must not boot an unrecorded candidate attempt.

## Loader integration contract (not implemented)

The loader adapter is responsible for:

1. Locating both marker copies from a trusted, deterministic location.
2. Validating both records and selecting the highest valid sequence.
3. Refusing candidate selection if neither record validates.
4. Persisting each attempt increment before handing off to the candidate.
5. Selecting active immediately when attempts are exhausted or ROLLING_BACK is read.
6. Never selecting candidate while ROLLING_BACK is durable.
7. Providing a recovery path if marker persistence fails or the marker store is
   unavailable.

The loader must not infer trust from the marker CRC. CRC detects accidental corruption;
it is not an authenticity mechanism. Slot contents, boot arguments, kernel collection,
and update metadata require a separate cryptographic trust chain.

## Power-loss matrix

| Interruption point | Expected recoverable state | Evidence status |
|---|---|---|
| Before temp creation | Both old copies | Code path; fault injection NOT RUN |
| During temp write | Other copy remains valid; temp ignored | Code path; fault injection NOT RUN |
| After temp fsync, before rename | Other copy remains valid; temp ignored | Code path; fault injection NOT RUN |
| After rename, before directory fsync | New copy may be visible; durability indeterminate | Requires filesystem fault injection |
| After directory fsync succeeds | New directory entry requested durable by filesystem API | Requires target-filesystem validation |
| Concurrent writers | Not guaranteed | Explicitly unsupported |

## Acceptance gates

- `make test`: host build, marker tests, transaction tests, and CLI exit-code tests.
- Persistence fault injection: NOT RUN until a deterministic filesystem test harness
  exists; ordinary process termination is not equivalent to power-loss simulation.
- macOS/APFS and PureDarwin filesystem semantics: NOT RUN.
- QEMU x86_64 and arm64 boot integration: NOT RUN.
- Firmware/UEFI variable atomicity and secure-boot trust: INSUFFICIENT EVIDENCE.

No loader, firmware, boot arguments, root-volume selection, or system partition is
modified by this increment.
