# Apple Cider governance plan for NORTHSTAR

**Status: work orders staged, not dispatched. No code build or target execution is claimed by this integration plan.**

## Pinned inputs

- NORTHSTAR base: `main` at `567eebd242aa95a732084a532c00ace47bc05183` (merge of PR #11).
- Apple Cider: `ljrseals-dev/apple-cider`, v0.1.0, pinned to `c1bf10b5f07320f89e23934d739bff2f25636974`.
- Work-order contract: Apple Cider `orchestration/work_order.py`.
- Review roles: `review_falsifier` and `review_attack_validator`.

The plan is stored in `northstar-work-orders.json`; its structure is constrained by `northstar-work-orders.schema.json`.

## Why dispatch is disabled

The current Apple Cider CLI is not safe to treat as a ready-to-run Northstar conductor:

1. `entrypoints/cli.py` points to `https://api.example.com/v1` and model `placeholder`; this is not a configured provider.
2. Its `--dry-run` argument uses `store_true` with `default=True`, so the CLI has no argument that turns dry-run off.
3. Its default `allowed_specialists=set()` is interpreted by `Scope.assert_specialist_allowed` as unrestricted, not deny-all.
4. The current deterministic `Conductor.plan()` is hard-coded to a lab deployment / artifact extraction / static audit workflow; it does not natively plan NORTHSTAR engineering milestones.
5. The current work-order state model does enforce reviewer-only VERIFIED/FALSIFIED transitions and requires both falsification paths to pass before VERIFIED. Those gates are retained as the governance contract, not represented as having been executed here.

Therefore this plan is declarative and remains `STAGED_NOT_DISPATCHED`. No API request, specialist dispatch, repository write, firmware operation, or telemetry is initiated by this file.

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

## Build boundary retained

The current NORTHSTAR main branch contains host-testable marker, transaction, GNU-EFI storage adapter, and persist-before-handoff policy code. PR #11's exact-head Ubuntu `make test` and GNU-EFI x86_64 syntax check were reported as passing in its PR record. The same record says macOS host tests were queued and GNU-EFI linking, QEMU/OVMF, ESP fault injection, and PureDarwin boot were NOT RUN.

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
