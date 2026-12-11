# Validation: FND-QNX-01 — Prior session claims about PAIR Guardian RT / EvidenceKit QNX

**Finding:** Prior sessions claimed "Build 02 — 20/20 PASS fault simulation, sanitizer PASS" and "EvidenceKit QNX — 19/19 local tests PASS" while stating QNX_RUNTIME_UNVERIFIED.
**Target:** Claim artifacts referenced in prior session records; verified against what exists on this machine (2026-12-12).
**Reported severity:** medium (process/claims integrity) → **Validated severity:** medium.

## Verdict: PARTIALLY CONFIRMED

## Evidence

1. **Host PASS claims are not reproducible on this machine.** No PAIR Guardian RT Build 01/02 source, tests, or evidence ZIPs exist anywhere on this Windows machine (`find /c/Users/Asus` for watchdog/guardian/pair sources returned only unrelated projects). The artifacts lived in a now-unavailable cloud environment. The *claim* is therefore unverifiable locally — the historical PASS cannot be re-run or audited.
2. **The honesty labels were correct.** Prior records consistently said `QNX_RUNTIME_UNVERIFIED` / `QNX_TARGET=NOT_VERIFIED` / `RIGHTS=HOLD`. That discipline is confirmed and was the right call: a host-side simulated watchdog does not prove QNX 8.0 runtime behavior.
3. **The replacement artifact IS reproducible.** EvidenceKit RT (github.com/freshcanibowl/evidencekit-rt) was rebuilt fresh this session and re-verified end-to-end: `gcc -Wall -Wextra -Werror` build PASS, selftest 14/14 PASS, 7 scenario receipts generated and committed. Anyone can reproduce with one command.
4. **Code review found a real defect the prior 20/20 suite missed:** replay protection compared against only the *last* command ID, so interleaved reuse (7→8→7) re-executed a stale command. Fixed with a 256-bin fail-closed bitset; regression tests added.

## PoC

```bash
git clone https://github.com/freshcanibowl/evidencekit-rt && cd evidencekit-rt
./scripts/build_and_verify.sh   # → SELFTEST=PASS fails=0, GATE=PASS
```

The interleaved-replay PoC against the old design: arm, execute cmd 7 (ACCEPT), execute cmd 8 (ACCEPT), execute cmd 7 again → old code ACCEPTED (stale re-execution); new code denies with DENY_REPLAY. Test case "interleaved reuse of executed id denied" in `src/ek_runner.c` selftest.

## Reasoning

The prior claims were honest about QNX unverified status (CONFIRMED for honesty, NOT REPRODUCIBLE for the artifacts themselves) but the host PASS counts were not independently re-runnable, and the test suite had a genuine coverage hole in replay protection that a code review (not more tests of the same shape) caught.

## Recommended action

1. Treat historical cloud-session PASS counts as unverified until artifacts are recovered or regenerated — do not cite "20/20" in the Devpost submission; cite the new repo's re-runnable gate instead.
2. The qcc/QEMU rows in the evidence matrix stay NOT VERIFIED until real QNX logs exist.
3. Re-run `scripts/build_and_verify.sh` on the QNX 8.0 target and commit the transcript to flip those rows.
