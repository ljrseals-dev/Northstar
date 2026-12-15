# Contributing to NORTHSTAR

## Evidence and test claims

- Never describe a test as passing unless it was actually executed for the exact
  commit and the output or CI run is available.
- State the platform and scope: for example, "host Linux tests passed" is not
  "PureDarwin tests passed."
- Mark planned but unexecuted work **NOT RUN** or **DOCUMENTED NOT EXECUTED**.
- Transaction fuzzing on a host is simulation only. It is not loader, firmware,
  filesystem power-loss, or boot-chain validation.
- A Linux host build is not proof of Darwin or PureDarwin compatibility.
- Do not upgrade STATUS.md evidence labels without attaching reproducible commands,
  environment details, logs, hashes, and the tested commit.
- Do not claim NORTHSTAR works as an operating system, boot manager, or recovery
  system until the relevant end-to-end target tests have actually been completed.

## Scope and safety

- Preserve upstream PureDarwin and third-party notices and licenses.
- Do not copy or modify upstream code without checking its license and retaining
  required notices.
- Do not run destructive boot, ESP, firmware-variable, or root-volume experiments
  on a host or production system. Use disposable QEMU images and firmware state.
- Do not add automatic boot modifications or unattended repair behavior without
  an independently reviewed design and explicit acceptance.
- Keep changes on feature branches and require review before merging.
