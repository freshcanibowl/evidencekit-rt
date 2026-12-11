# EvidenceKit RT — Demo Video Script (target 2:45, must stay under 3:00)

Record at 1920×1080. No copyrighted music — use silence or self-made tone.
Screen content only; voiceover or captions. Captions recommended.

## Shot list

### 0:00–0:15 — Hook (terminal, README open)
Show the README evidence matrix with ✅ and ⏳ rows side by side.
VO: "Real-time safety claims are usually demos. EvidenceKit RT makes them
replayable evidence — and it tells you exactly what is proven and what is not."

### 0:15–0:45 — One-command gate (terminal)
Type and run:
./scripts/build_and_verify.sh
Let the viewer see BUILD=PASS, the 14 selftest lines, SELFTEST=PASS fails=0,
the 7 scenarios, GATE=PASS.
VO: "One command compiles with all warnings as errors, runs fourteen safety
selftests, and replays every fault scenario. Every PASS you see corresponds
to a committed log file."

### 0:45–1:30 — Fault injection (terminal + scenario file open)
Show `scenarios/ai_timeout.jsonl` in the editor. Run it through the runner.
Highlight receipts: ACCEPT at t=5, DENY_EXPIRED at t=200, heartbeat denied
at t=201, execute denied at t=202.
VO: "Scenarios are data — a few JSON lines. Here the AI service hangs, the
window expires, and the supervisor fails closed: no heartbeat can revive a
dead window, and no action executes after expiry."

### 1:30–2:00 — Replay protection (terminal)
Run `scenarios/duplicate_command.jsonl`. Highlight DENY_REPLAY receipts.
VO: "Replayed commands are denied — immediately, interleaved, even on a hash
collision. Collisions fail closed: a rare false denial is safe; a missed
replay is not."

### 2:00–2:30 — QNX path (editor: CODELAB.md §5, then QNX_PORT_NOTES.md)
Show the qcc command and the QEMU boot block; if the QEMU target run has
been captured by recording time, show 10 seconds of the actual QNX boot +
selftest transcript instead of the editor.
VO: "The core compiles unchanged with QNX 8.0's qcc and runs on a QEMU
target — same receipts, same decisions. The codelab walks the full path
from host verification to a QNX target using QNX's official setup guides."

### 2:30–2:45 — Close (README matrix again)
VO: "EvidenceKit RT: don't claim reliability — prove it, one receipt at a
time. Apache… " (no) → "MIT-licensed at github.com/freshcanibowl/
evidencekit-rt."

## Recording notes
- Font size ≥ 16pt terminal.
- Pre-stage commands; do not type faster than the viewer can read.
- If QEMU run is captured, cut the editor shot to 15s and give QEMU 25s.
- End card: repo URL + "Build 54203 / DoraHacks" NOT needed here (that was the
  other competition); end card = repo URL only.
