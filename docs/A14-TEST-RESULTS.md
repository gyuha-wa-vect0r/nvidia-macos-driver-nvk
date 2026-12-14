# A14 Build 04 validation

Tested on ASUS TUF Gaming A14 FA401UV, RTX 4060 Laptop GPU, macOS Tahoe. Build 04 was loaded with `nvfblate=1 nvfbstandby=2` on 2026-12-15 (KST).

## Software checks

The local build run reported 13/13 selected upstream regression scripts passing and 2/2 additional C++ harnesses passing. The NVRMFB and NVAccel compilation/link warning counters were zero and no added or removed undefined external symbols were reported. The build wrapper did report a missing NVIDIA Darwin RM `compile_cmds.sh` file, as in the earlier Build 03; this is retained here as a limitation.

The two additional harnesses in `tools/a14/` are snapshots extracted from the tested production logic with mock dependencies, not end-to-end hardware tests. They cover slot eligibility, option parsing, activation ordering, independent failure/retry, duplicate suppression and reference balancing. To rerun the snapshots from the repository root:

```sh
clang++ -std=c++17 -Wall -Wextra tools/a14/DualStandby-Test.cpp -o /tmp/a14-dual-test
/tmp/a14-dual-test
clang++ -std=c++17 -Wall -Wextra tools/a14/StandbyEligibility-Test.cpp -o /tmp/a14-eligibility-test
/tmp/a14-eligibility-test
```

Rerun the upstream Python regression scripts as well, especially `tools/test_nvrmfb_hotplug_lifecycle.py`, `tools/rotation/controller_identity_test.py` and the scanout tests.

## Hardware observations

The table reports two consecutive samples of cumulative successful accelerated display transactions per external head. These counters are not frame rates.

| Stage | HDMI (head 1) | Right USB-C (head 2) | Observation |
|---|---:|---:|---|
| Boot, neither connected | 0 to 0 | 0 to 0 | No phantom display reported |
| HDMI first | 22 to 24 | 0 to 0 | GUI works |
| Add USB-C | 82 to 85 | 30 to 33 | Three displays work |
| Remove HDMI | 105 to 105 | 85 to 89 | USB-C remains active |
| Reconnect HDMI | 139 to 142 | 139 to 142 | Three displays work |
| Remove USB-C | 228 to 231 | 156 to 156 | HDMI remains active |
| Reconnect USB-C | 285 to 288 | 189 to 192 | Both restored (operator confirmed) |

All sampled transaction failure, flip refusal, async refusal and async drop counters were zero. The WindowServer PID remained unchanged (201); the three registered framebuffer identities also remained stable. The published, registered and piped head masks were all `0x7` and AGDC reported three framebuffer entries throughout. No manual sysctl trigger or WindowServer restart was used in this sequence. The touchpad and internal display were reported working during the sequence.

The last interactive answer was mistyped (`ys` instead of `yes`); the operator immediately corrected it. The script stopped before its final packaging stage, but the preceding measurements and operator confirmation support the last reconnection result. This is not a full long-term stability qualification.

## Remaining checks

- Fresh boot with USB-C first, followed by HDMI.
- Both monitors detached and reattached repeatedly; boot with external displays already attached.
- Full system sleep/wake, extended workload and long-duration stability.

Only sanitized observations are recorded here. Raw system logs, serial numbers, EFI, Apple files and binaries are intentionally excluded.
