# EvidenceKit RT

**A fault-injection evidence harness for real-time safety supervisors targeting QNX 8.0.**

EvidenceKit RT answers one engineering question: *when a real-time component claims its safety logic is reliable, how do you prove it behaves correctly under failure?*

It ships a small, deterministic C safety supervisor (authorization windows, watchdog deadlines, replay protection, monotonic-clock enforcement — all fail-closed) plus a host-side harness that drives fault-injection scenarios against it and emits machine-readable evidence receipts.

**License: MIT.** Status badges below are honest — each claim links to the exact evidence artifact in `evidence/`.

## Verified claims (evidence matrix)

| Claim | Status | Evidence artifact |
|---|---|---|
| Compiles clean with `gcc -std=c11 -Wall -Wextra -Werror -O2` | ✅ PASS | `evidence/selftest.log` (regenerate via gate) |
| 14/14 selftest cases pass (authorization, deadline, watchdog, replay, clock, malformed) | ✅ PASS | `evidence/selftest.log` |
| 7 fault-injection scenarios produce receipts | ✅ PASS | `evidence/*.receipts.log` |
| Unauthorized actions denied | ✅ PASS | `evidence/unauthorized_request.receipts.log` |
| Replayed commands denied (immediate, interleaved, bin-collision) | ✅ PASS | `evidence/duplicate_command.receipts.log`, selftest |
| Deadline expiry is fail-closed; heartbeats cannot revive | ✅ PASS | `evidence/ai_timeout.receipts.log`, `evidence/watchdog_heartbeat.receipts.log` |
| Clock regression denied | ✅ PASS | `evidence/clock_regression.receipts.log` |
| Builds with QNX 8.0 `qcc` | ⏳ NOT VERIFIED | requires QNX SDP 8.0 (free non-commercial license) |
| Runs on QNX 8.0 QEMU target | ⏳ NOT VERIFIED | requires QSTI image; see codelab |

`⏳` means we have not done it and will not claim it until we have logs.

## Repository layout

```
src/evidencekit_rt.h    supervisor API + design rules R1–R6
src/evidencekit_rt.c    deterministic core — no OS calls; compiles with qcc or gcc
src/ek_runner.c         selftest + JSONL scenario runner (receipt stream)
scenarios/*.jsonl       fault-injection scenarios (AI timeout, deadline miss,
                        duplicate command, unauthorized request, clock
                        regression, watchdog heartbeat, restart recovery)
scripts/build_and_verify.sh   one-command verification gate
codelab/                hands-on tutorial (host verification + QNX/QEMU port)
evidence/               receipts and logs from real runs
```

## Quick start (host verification, no QNX needed)

Linux, WSL, or macOS with gcc/clang:

```bash
./scripts/build_and_verify.sh
```

Expected tail of output:

```
SELFTEST=PASS fails=0
GATE=PASS
```

Every scenario prints one JSON receipt per event:

```json
{"decision":"DENY_REPLAY","t":2,"cmd":7,"exec_count":1}
```

## Building for QNX 8.0

The core (`evidencekit_rt.c`) has zero OS-specific calls — it compiles unchanged with `qcc`:

```bash
# In a QNX SDP 8.0 environment (source $QNX_HOST/.../qnxsdp-env.sh or on-target):
CC=qcc ./scripts/build_and_verify.sh
```

For a QEMU target, follow `codelab/CODELAB.md` §5, which is based on the official
QNX codelabs (`qsti-qemu-on-wsl`, `setup-qsti-qemu-on-ubuntu`).

## Design rules enforced by the core

| Rule | Meaning | Where |
|---|---|---|
| R1 | No action without an authorized ARM | `ek_execute` |
| R2 | Deadline expiry is fail-closed, irrevocable | `ek_execute`, `ek_heartbeat` |
| R3 | Heartbeats extend, never revive | `ek_heartbeat` |
| R4 | Command IDs execute once; bin collisions deny (fail-closed) | `ek_execute` |
| R5 | Strictly monotonic time; regression fails closed | all entry points |
| R6 | Every decision returns a receipt | all functions |

## Safety boundary

This is a hackathon-grade reference implementation for testing real-time
safety patterns. It is **not** certified safety software and makes no claims
about medical, automotive, or industrial certification (IEC 62304, ISO 26262,
or similar).
