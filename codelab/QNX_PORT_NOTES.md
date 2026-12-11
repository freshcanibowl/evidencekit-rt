# QNX porting notes

## Why this builds on QNX 8.0 unmodified

`src/evidencekit_rt.c` uses only C11 standard headers (`stdint.h`, `stdbool.h`,
`string.h`). No POSIX, no QNX-specific calls. The runner (`ek_runner.c`) uses
only `stdio`/`stdlib`/`string` — equally portable.

The intended QNX-native integration (next layer, not required for the harness):

- `ChannelCreate()` / `MsgSend()` / `MsgReceive()` for IPC between the
  supervisor and its clients
- `TimerTimeout()` to bound message waits
- `CLOCK_MONOTONIC` via `clock_gettime()` as the receipt timestamp source
- a `mkqnximage` buildfile entry to add `ek_runner` to the QNX image

## Build commands

Host cross-compile (QNX SDP 8.0 environment):

```bash
qcc -Vgcc_nto x86_64 -std=c11 -O2 -o ek_runner_qnx src/evidencekit_rt.c src/ek_runner.c
```

On-target self-hosted (QNX Developer Desktop in QSTI):

```bash
qcc -std=c11 -O2 -o ek_runner_qnx src/evidencekit_rt.c src/ek_runner.c
./ek_runner_qnx --selftest
```

## Buildfile fragment (for a custom QNX image)

```
/home/qnxuser/ek_runner_qnx=/usr/bin/ek_runner_qnx
```

## Verification status

- [x] Host (gcc 15, Ubuntu 24.04/WSL2): BUILD=PASS, SELFTEST 14/14, 7 scenarios
- [ ] qcc cross-compile: requires QNX SDP 8.0 install — pending
- [ ] QSTI/QEMU run: requires QSTI image — pending

Honesty rule: we check boxes only when the log is committed under `evidence/`.
