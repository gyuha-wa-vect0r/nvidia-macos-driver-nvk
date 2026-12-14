# A14 dual external display hot-plug (Build 04)

An experimental driver contribution based on [HighDelay/nvidia-macos-driver-nvk](https://github.com/HighDelay/nvidia-macos-driver-nvk), pinned to `c483aa8b1da76cfccf0a820aac95c3efb3847768`. This is a hardware-specific, noncommercial research and testing project, not an official upstream release. The upstream LICENSE and copyright notices are unchanged.

## Problem

On the tested ASUS TUF Gaming A14 FA401UV (RTX 4060 Laptop GPU, macOS Tahoe 26.7.3 / Darwin 25.6.0), external displays could be detected and modeset after boot without becoming usable GUI displays. A manually triggered NVAccel registration and WindowServer restart could recover some configurations. The single-standby path also exhibited an initial dummy scanout DMA mapping failure and an inactive display pipe.

## Implementation

- Build 01: separate late NVAccel registration from the standby option (`nvfblate=1`). This registered newly published framebuffer slots but did not by itself make WindowServer adopt them.
- Build 02: publish the real `NVRMKMSHead` mapping after a successful standby modeset.
- Build 03: defer accelerator scanout resource initialization for a reserved NVIDIA framebuffer without a real head mapping. This avoided the observed dummy scanout failure and enabled automatic single-monitor hot-plug on both tested ports.
- Build 04: support up to two reserved standby framebuffers, collect and retain eligible slots under the enumeration lock, then activate and notify each outside that lock. Compute the reservation budget from the planned head count and extend scanout deferral to both slots.

The approach pre-publishes slots so the display stack can adopt them at startup; it does not implement arbitrary dynamic WindowServer adoption of new framebuffer objects. The two slots are assigned in connection order, not permanently tied to a specific port.

## Experimental configuration

The tested configuration used `nvfblate=1 nvfbstandby=2` (with the existing NVIDIA driver configuration). `nvfbstandby=0` disables standby reservation; `1` requests one slot; `2` requests two. The source retains OS, hardware-head and slot limits. Do not blindly replace an existing EFI or kernel collection with files from another machine.

Build the modified NVRMFB and NVAccel with the matching upstream toolchain, Tahoe SDK/build configuration and NVIDIA 620.70.06 headers prepared using the upstream compatibility patches. Preserve the installed bundle metadata when deploying replacement binaries. This branch contains source changes and tests only; it does not ship Apple files, kernel collections, EFI data, or compiled driver packages. A backup and recovery path are necessary for experimental kernel driver installation.

## Validation and limitations

See [A14-TEST-RESULTS.md](A14-TEST-RESULTS.md). The observed success is limited to the tested hardware and cable sequence. Cold-boot USB-C-first in Build 04, boot with external monitors attached, full system sleep/wake and long-duration stability remain to be verified. Left USB4 output, AMD dynamic MUX and keyboard backlight are out of scope. No claim of generic hardware compatibility or upstream acceptance is made.

Development and documentation were AI-assisted; the author carried out the builds and hardware tests on the target laptop.
