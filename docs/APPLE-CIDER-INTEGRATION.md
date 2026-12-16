# Apple Cider governance plan for NORTHSTAR

**Status: work orders staged, not dispatched. No code build or target execution is claimed by this integration plan.**

## Pinned inputs

- NORTHSTAR base: `main` at `567eebd242aa95a732084a532c00ace47bc05183` (merge of PR #11).
- Apple Cider: `ljrseals-dev/apple-cider` main at `5a613ad596a0fb662323187a93a638e64ca7d3ab` (PR #9, guarded NORTHSTAR runner).
- Work-order contract: Apple Cider `orchestration/work_order.py`.
- Review roles: `review_falsifier` and `review_attack_validator`.

The plan is stored in `northstar-work-orders.json`; its structure is constrained by `northstar-work-orders.schema.json`.

## Why dispatch is disabled

The generic Apple Cider CLI remains unconfigured and is not a ready-to-run Northstar conductor:

1. `entrypoints/cli.py` points to `https://api.example.com/v1` and model `placeholder`; this is not a configured provider.
2. Its `--dry-run` argument uses `store_true` with `default=True`, so the CLI has no argument that turns dry-run off.
3. Its default `allowed_specialists=set()` is interpreted by `Scope.assert_specialist_allowed` as unrestricted, not deny-all.
4. The current deterministic `Conductor.plan()` is hard-coded to a lab deployment / artifact extraction / static audit workflow; it does not natively plan NORTHSTAR engineering milestones.
5. The current work-order state model does enforce reviewer-only VERIFIED/FALSIFIED transitions and requires both falsification paths to pass before VERIFIED. Those gates are retained as the governance contract, not represented as having been executed here.

Apple Cider now also provides the dedicated `apple-cider-northstar` command. It preflights the clean target checkout, defaults to dry-run, and delegates Research / Builder / Critic to the separate Coding-agent runner; live execution still requires a local `cma` binary and model server. Its prompt-level scope is not an OS sandbox. The eight Apple Cider work orders in this plan remain declarative and `STAGED_NOT_DISPATCHED`; no specialist dispatch is initiated by this file.

## NORTHSTAR work-order sequence

| ID | Specialist | Work |
|---|---|---|
| northstar-ac-001 | free_auditor | Read-only source, branch, PR, build and evidence inventory |
| northstar-ac-002 | free_auditor | Review open Darwin provider PR #2 without modifying or merging it |
| northstar-ac-003 | free_auditor | Map current EFI and xnu-loader integration gaps |
| northstar-ac-004 | report_writer | Produce platform-specific acceptance matrix |
| northstar-ac-005 | report_compliance | Check provenance, license boundaries and evidence claims |
| northstar-ac-006 | review_falsifier | Independently try to falsify the claims |
| northstar-ac-007 | review_attack_validator | Blind replay of the sanitized acceptance evidence |
| northstar-ac-008 | report_writer | Propose one bounded next implementation increment |

All work orders begin in `created`, with empty evidence references and no falsification verdicts. Dependencies are explicit. A task is not VERIFIED merely because a work order exists or a report has been written.

## Host build CI

The `.github/workflows/northstar-host-build.yml` workflow runs `make clean`, `make all`, and `make test` on disposable Ubuntu and macOS GitHub-hosted runners. It records the checked-out commit, host/compiler versions, exact command output, and a SHA-256 log digest as downloadable workflow artifacts. The existing `NORTHSTAR host tests` workflow also runs the host suite on both platforms. These are host checks only; they do not validate PureDarwin, EFI linking, QEMU/OVMF, firmware, ESP persistence, or boot-chain integration. CI evidence does not automatically mark any Apple Cider work order VERIFIED.

## Build boundary retained

The current NORTHSTAR main branch contains host-testable marker, transaction, GNU-EFI storage adapter, and persist-before-handoff policy code. On PR #12's latest tested merge ref `079b72bcdca498ae4f3579a5b4d54fe3e9cb4b62`, host test workflow run #76 passed `make test` on Ubuntu; previous host test run #73 passed on Ubuntu and macOS at merge ref `9543247a29506bfb07a56188ad385915a3010ff3`. GNU-EFI 4.0.2 x86_64 syntax-check run #59 passed at the latest merge ref. The new host build workflow run #4 passed `make clean`, `make all`, and `make test` on Ubuntu and uploaded artifact SHA-256 `00beb061953c5d507baa505349925e6671f54468941000facd0cfd73dc7cc001`. The new host-build workflow's macOS job was still queued; the existing host-tests workflow had passed on macOS in run #73. GNU-EFI linking, QEMU/OVMF, ESP fault injection, and PureDarwin boot remain NOT RUN.

The following remain separate acceptance gates:

- GNU-EFI link and firmware execution.
- Disposable QEMU/OVMF testing, including persistence fault injection.
- PureDarwin 2026.12 x86_64 and arm64 guest builds and boots.
- Explicit ESP/marker-volume discovery and slot-to-root-volume/kernel/boot-args mapping.
- Authenticity/trust design for markers and boot artifacts; CRC32 is not authentication.
- COMMITTING crash-window / third-strike policy.
- End-to-end boot-chain handoff and health/rollback behavior.

No Apple Cider work order may convert host-only tests, syntax checks, simulations, or documentation into PureDarwin VERIFIED evidence.

## Approval and write policy

- One repository per write session.
- Preserve existing branches and open PRs; do not force-push or merge as part of this plan.
- Keep PR #2 open and untouched.
- Any implementation proposal must identify exact base SHA, feature branch, files, tests, rollback strategy, and evidence requirements before a separate write session.
- No changes to PureDarwin or xnu-loader upstream.
- No ESP, disk, firmware-variable, boot configuration, or root-volume writes.
- Missing evidence remains `NOT RUN`, `DOCUMENTED NOT EXECUTED`, or `INSUFFICIENT EVIDENCE`.

## Provenance

This integration adds only NORTHSTAR-side planning artifacts. Apple Cider remains a separately licensed Apache-2.0 repository and is not vendored or modified. NORTHSTAR retains its MIT license and upstream attribution boundaries.
