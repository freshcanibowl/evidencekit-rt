# EvidenceKit RT Codelab — From Zero to Fault-Injection Evidence on QNX 8.0

*Level: intermediate · Platforms: host (Linux/WSL/macOS) + QNX 8.0 QEMU · Duration: ~45 min*

## 1. What you will learn

- Run the EvidenceKit RT verification gate on any host machine.
- Understand the six safety rules (R1–R6) enforced by the supervisor core.
- Write your own fault-injection scenario and read its evidence receipts.
- Build the same core for QNX 8.0 with `qcc` and run it on a QEMU target.

## 2. Prerequisites

- Any host with `gcc` or `clang` (Windows users: WSL2 Ubuntu works — see the
  official codelab [qsti-qemu-on-wsl](https://github.com/qnx/codelabs/tree/main/markdown/qsti-qemu-on-wsl))
- For the QNX section: a free non-commercial QNX 8.0 license
  ([get one here](https://www.qnx.com/getqnx)) and the QNX Software Center.

## 3. Run the host verification gate (5 min)

```bash
git clone https://github.com/freshcanibowl/evidencekit-rt.git
cd evidencekit-rt
./scripts/build_and_verify.sh
```

You should see `SELFTEST=PASS fails=0` and `GATE=PASS`. The gate compiles with
`-Wall -Wextra -Werror`, runs 14 safety selftests, and replays every scenario
in `scenarios/`, writing receipts to `evidence/`.

## 4. Write your first fault-injection scenario (10 min)

Create `scenarios/my_first.jsonl`:

```jsonc
{"t": 0,  "op": "arm",     "window": 100}   // open a 100 ms window
{"t": 10, "op": "execute", "cmd": 1}        // accepted
{"t": 10, "op": "execute", "cmd": 1}        // replay -> denied
{"t": 99, "op": "execute", "cmd": 2}        // still inside window
{"t": 100,"op": "execute", "cmd": 3}        // exactly at deadline -> denied
```

Run it:

```bash
./build/ek_runner --scenario < scenarios/my_first.jsonl
```

Expected receipts:

```
{"decision":"ACCEPT","t":0,"cmd":0,"exec_count":0}
{"decision":"ACCEPT","t":10,"cmd":1,"exec_count":1}
{"decision":"DENY_REPLAY","t":10,"cmd":1,"exec_count":1}
{"decision":"ACCEPT","t":99,"cmd":2,"exec_count":2}
{"decision":"DENY_EXPIRED","t":100,"cmd":3,"exec_count":2}
```

**Exercise:** change `{"t": 99, ...}` to `{"t": 50, ...}`. The receipt becomes
`DENY_CLOCK` — rule R5 rejects timestamps older than the newest one seen. A
real-time supervisor that trusts a wall clock that jumps backwards is unsafe;
this core never does.

## 5. Build for QNX 8.0 (20 min)

The core is portable C11 with no OS calls, so the QNX build is a
one-variable change.

### 5.1 Get QNX 8.0

1. Request the free non-commercial license at <https://www.qnx.com/getqnx>
   (official codelab: `get-non-commercial-qnx-license`).
2. Install the QNX Software Center and QNX SDP 8.0.

### 5.2 Compile with qcc (host cross-compile)

```bash
# In the SDP environment:
source $QNX_HOST/etc/qnxsdp-env.sh     # path varies by install
cd evidencekit-rt
CC=qcc CFLAGS="-Vgcc_nto x86_64 -std=c11 -Wall -Wextra -Werror -O2" \
    make -f scripts/Makefile.qnx
```

Or directly:

```bash
qcc -Vgcc_nto x86_64 -std=c11 -O2 -o ek_runner_qnx \
    src/evidencekit_rt.c src/ek_runner.c
```

### 5.3 Run on a QEMU target

1. Download the Quick Start Target Image (QSTI) from the QNX Developer portal
   (official codelabs: `setup-qsti-qemu-on-ubuntu` / `qsti-qemu-on-wsl`).
2. Boot it:

   ```bash
   sudo qemu-system-x86_64 \
     --enable-kvm \
     -drive file=output/disk-qemu.vmdk,if=ide,id=drv0 \
     -kernel output/ifs.bin -serial mon:stdio -nographic \
     -smp 4 -m 4G
   ```

3. Copy `ek_runner_qnx` to the target (SSH is enabled on QSTI):

   ```bash
   scp ek_runner_qnx qnxuser@<target-ip>:~/tmp/
   ```

4. On the target:

   ```bash
   ./tmp/ek_runner_qnx --selftest
   ./tmp/ek_runner_qnx --scenario < my_first.jsonl
   ```

The receipts are identical to the host run — same decisions, same ordering.
That is the point: the evidence harness proves the safety logic, and QNX
provides the deterministic scheduling environment it will run in.

## 6. What to submit as evidence

For any project using this harness, capture and archive:

1. `selftest.log` — the full 14-case output including the `SELFTEST=PASS` line.
2. One `.receipts.log` per scenario.
3. The QNX-side run transcript (target boot + selftest output) when available.
4. The exact commit SHA of the code that produced them.

## 7. Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| `gcc: fatal error: stdint.h` | libc headers missing (WSL fresh install) | `sudo apt install build-essential` |
| QEMU extremely slow | no KVM (`/dev/kvm` absent) | enable virtualization in BIOS; on WSL2 it is present by default |
| `qcc: command not found` | SDP environment not sourced | `source $QNX_HOST/etc/qnxsdp-env.sh` |
| Scenario line exits with code 2 | malformed JSON event | every event needs `"t"` and the op-specific fields |

## 8. Next steps

- Add a scenario for your own supervisor's failure mode and open a PR —
  scenarios are plain JSONL, no framework code required.
- Read `src/evidencekit_rt.h` for the R1–R6 rule contract.
- The QNX-specific scheduling integration (channels, `MsgSend`/`MsgReceive`,
  `TimerTimeout`) is the natural next layer; see the official QNX 8.0 docs on
  interprocess communication.
