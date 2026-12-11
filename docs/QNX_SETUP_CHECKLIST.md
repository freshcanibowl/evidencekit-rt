# QNX SDP 8.0 Setup Checklist — EvidenceKit RT (Windows host, WSL2 target runner)

Target completion: 2026-12-13. Hackathon deadline: 2026-12-16 03:00 MYT.

## Status

| Step | Status | Notes |
|---|---|---|
| WSL2 Ubuntu with gcc 15.2 + make | ✅ DONE | host verification gate already PASS |
| QEMU 10.2.1 + KVM in WSL2 | ✅ DONE | `kvm-ok` → "KVM acceleration can be used" |
| myQNX account | ⬜ USER ACTION | https://www.qnx.com/account/login.html |
| Non-commercial QNX 8.0 license | ⬜ USER ACTION | https://www.qnx.com/getqnx (usually instant approval) |
| QNX Software Center (Windows) installed | ⬜ USER ACTION | https://www.qnx.com/download/group.html?programid=29178 |
| QNX SDP 8.0 installed via QSC | ⬜ USER ACTION | ~20 GB; install to default location |
| QSTI (Quick Start Target Image) for QEMU downloaded | ⬜ USER ACTION | via QSC or QNX Developer portal; produces `qemu/` dir with `ifs.bin` + `disk-qemu.vmdk` |
| Copy QSTI into WSL | ⬜ after QSTI | e.g. `\\wsl$\Ubuntu\home\<user>\qnx-qsti\` |
| Boot QEMU (codelab command) | ⬜ | command in §3 below |
| qcc cross-compile EvidenceKit RT | ⬜ | after SDP install — flips README row 8 |
| ek_runner --selftest inside QNX target | ⬜ | flips README row 9; scp the transcript to evidence/ |

Steps marked USER ACTION need your myQNX credentials and browser downloads —
I cannot do these for you, but everything else is scripted.

## 1. License (you, ~10 min, browser)

1. Create/log in to myQNX account.
2. Go to https://www.qnx.com/getqnx → request **QNX SDP 8.0 Non-Commercial** license.
3. Accept + deploy in myQNX License Manager.
4. Install QNX Software Center on Windows, then install **QNX SDP 8.0**.

## 2. Get the QSTI image (you, ~15 min)

Follow QNX's official doc: "QSTI for QEMU → Get the image" (linked from the
QNX Everywhere documentation). You end up with a `qemu/` directory containing
`output/ifs.bin` and `output/disk-qemu.vmdk`.

Move it into WSL, e.g.:

```powershell
# PowerShell
mv C:\Users\Asus\Downloads\qnx-qsti \\wsl$\Ubuntu\home\$env:USERNAME\qnx-qsti
```

## 3. Boot the target (scripted, in WSL)

```bash
cd ~/qnx-qsti/qemu
sudo qemu-system-x86_64 \
  --enable-kvm \
  -drive file=output/disk-qemu.vmdk,if=ide,id=drv0 \
  -kernel output/ifs.bin \
  -serial mon:stdio -nographic \
  -object rng-random,filename=/dev/urandom,id=rng0 \
  -device virtio-rng-pci,rng=rng0 \
  -smp 4 -m 4G \
  --cpu host,host-phys-bits-limit=40
```

Boot to the QNX prompt. Note the target IP (or use QNX Developer Desktop).

## 4. Cross-compile + target run (scripted)

With SDP installed on Windows, the SDP shell provides `qcc`. Two options:

**Option A — cross-compile on Windows SDP shell:**
```bat
:: QNX SDP environment
qcc -Vgcc_nto x86_64 -std=c11 -O2 -o ek_runner_qnx src\evidencekit_rt.c src\ek_runner.c
:: copy to WSL QSTI dir, then scp into target
scp ek_runner_qnx qnxuser@<target-ip>:~/tmp/
```

**Option B — self-hosted compile inside QNX target** (QSTI includes Developer
Desktop with qcc): paste sources via SSH and compile on-target.

Then on target:
```bash
./tmp/ek_runner_qnx --selftest | tee selftest_qnx.log
./tmp/ek_runner_qnx --scenario < scenarios/duplicate_command.jsonl
```

Capture the transcript → commit to `evidence/` → README rows flip to PASS.

## 5. Fallback if license/QSTI is delayed past 2026-12-14

Submit as-is: the host-tool path is explicitly eligible under the rules
("A host-based tool ... that builds, tests, analyzes, or otherwise supports
software targeting QNX 8.0"), and our evidence matrix honestly marks the QNX
rows NOT VERIFIED. Do not block submission on §4.
