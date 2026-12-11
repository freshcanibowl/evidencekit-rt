# Devpost Submission Draft — EvidenceKit RT

**Category:** Developer Tooling & Host Tools
**Repo:** https://github.com/freshcanibowl/evidencekit-rt
**Codelab:** https://github.com/freshcanibowl/evidencekit-rt/blob/main/codelab/CODELAB.md
**Video:** [to be recorded — see docs/VIDEO_SCRIPT.md]

---

## Short description (form field, <300 chars)

Fault-injection evidence harness for real-time safety supervisors targeting QNX 8.0. Deterministic C11 core, 14 safety selftests, 7 JSONL fault scenarios, one-command verification gate. Every claim ships with replayable evidence receipts — or an honest NOT VERIFIED label.

## Inspiration

Real-time developers can demonstrate a happy path in seconds — and that is exactly the problem. The hard question is never "does the watchdog work when everything is fine?" but "does authorization fail closed when the AI hangs, a message replays, or the clock jumps backwards?"

Teams building safety-critical QNX components have no lightweight way to prove those answers to a reviewer. Evidence is usually an ad-hoc console session nobody can replay.

## What it does

EvidenceKit RT is a host-based tool that builds, tests, and analyzes software targeting QNX 8.0:

1. **A portable C11 safety supervisor core** enforcing six rules (R1–R6): no action without authorization, fail-closed deadline expiry, heartbeats extend but never revive, one-shot command execution with fail-closed replay bins, strict monotonic time, and a receipt for every decision.
2. **A scenario runner** that drives the core with plain JSONL fault-injection scenarios — AI timeout, deadline miss, duplicate command, unauthorized request, clock regression, watchdog heartbeat loss, restart recovery — and emits one JSON evidence receipt per decision.
3. **A one-command verification gate** (`scripts/build_and_verify.sh`) that compiles with `-Wall -Wextra -Werror`, runs 14 selftests, and replays every scenario, archiving logs under `evidence/`.

The core compiles unchanged with QNX 8.0's `qcc` (`qcc -Vgcc_nto x86_64 -std=c11 ...`), so the same evidence you generate on the host can be regenerated on a QNX 8.0 QEMU target. The bundled codelab walks from host verification to a QSTI/QEMU run using QNX's official setup codelabs.

## How we built it

- C11, no external dependencies; the core has zero OS-specific calls so it compiles with both `gcc` and `qcc`.
- Verification gate written as a POSIX shell script that runs on Linux/WSL/macOS hosts.
- Scenarios are data, not code: each fault is a few JSONL lines any engineer (or judge) can read and extend.
- The replay-protection design was hardened through a review that found an interleaved-replay hole (executing IDs 7→8→7 re-ran command 7); it now uses a 256-bin fail-closed bitset with regression tests.

## Challenges we ran into

- QNX environment setup (license, Software Center, QSTI) is the biggest friction in the ecosystem — QNX's own codelabs dedicate three tutorials to it. We turned our setup path into a checklist (`docs/QNX_SETUP_CHECKLIST.md`) so judges can reproduce.
- Designing replay protection that is fail-closed under hash-bin collisions, not just under exact duplicates.
- Resisting the temptation to mark unverified rows as PASS: the README evidence matrix states exactly which claims have committed logs and which do not.

## Accomplishments we're proud of

- Every PASS in the README links to a real, committed, replayable artifact.
- A code review caught a real safety bug the original test suite missed — and the fix plus regression tests are in the repo.
- The honesty matrix (PASS vs NOT VERIFIED) is itself a demonstration of the tool's philosophy.

## What we learned

- Fail-closed design is a discipline: every ambiguity (bin collision, clock regression, malformed command) must resolve to "deny".
- Reproducibility is the difference between an assert and evidence: `SELFTEST=PASS fails=0` means nothing unless a stranger can regenerate it in one command.

## What's next

- QNX-side logs: qcc cross-compile and QEMU target selftest transcript (in progress; see the honest matrix).
- HTML evidence reports with sign-off fields for compliance workflows.
- Industry scenario libraries (medical device, automotive) and an agent skill pack that lets AI coding agents write scenarios and audit receipts against R1–R6.

## Built with

c, qnx-8.0, gcc, qemu, wsl2, posix-shell, jsonl, git

## Evidence of QNX use (per submission requirements)

- **QNX-targeted build path:** the core compiles with `qcc -Vgcc_nto x86_64` (QNX SDP 8.0 toolchain) — commands in `codelab/CODELAB.md` §5.2 and `codelab/QNX_PORT_NOTES.md`.
- **QNX 8.0 target instructions:** QSTI/QEMU boot, scp, and on-target run are documented step-by-step in the codelab §5.3, referencing official QNX codelabs.
- **QNX-specific guidance embedded:** `codelab/QNX_PORT_NOTES.md` maps the supervisor onto QNX IPC primitives (`ChannelCreate`/`MsgSend`/`MsgReceive`, `TimerTimeout`, `CLOCK_MONOTONIC`) and includes a `mkqnximage` buildfile fragment.
- **Status honesty:** qcc/QEMU rows in the README matrix are marked NOT VERIFIED until real logs are committed — we claim the path, not the receipt, until we have both.
