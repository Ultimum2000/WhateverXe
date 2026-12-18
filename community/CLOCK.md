# Tiger Lake GT2 clock scaling • experimental v2

Can we reduce GPU power during light work while retaining full-load throughput? On one HP EliteBook x360 1040 G8, video playback and moving windows took less GPU power. Short, intermittent jobs slowed down. Independent measurements are welcome.

This is an unofficial source experiment based on the [public recorder and CSB branch](https://github.com/Ultimum2000/WhateverXe/tree/b396c7045b53e50cba96b04db904c73ef4f7ea38). [Clock changes only, relative to that base](https://github.com/Ultimum2000/WhateverXe/compare/b396c7045b53e50cba96b04db904c73ef4f7ea38...tgl-gtclock-v2). The older POSH testing guide and its build are separate. No EFI, prebuilt kext or Apple binaries are included in this change.

## What changed

The host scheduler supplies engine activity through context switches. A timer adapts frequency requests to busy time, within the hardware bounds and Apple's cap. Firmware and power limits still determine actual speed. The driver leaves RP_CONTROL, idle hysteresis and package power limits alone. Media gating is separately selectable and excludes the render gating bit. The worker can use forcewake after GPU activity. Recording has overhead.

Frequency decisions follow [Intel i915 intel_rps.c](https://github.com/torvalds/linux/blob/741be8d29b7e/drivers/gpu/drm/i915/gt/intel_rps.c). Media gating draws on [rodgod-rr and the discussion in #292](https://github.com/b00t0x/WhateverXe/issues/292) and [intel_rc6.c](https://github.com/torvalds/linux/blob/741be8d29b7e/drivers/gpu/drm/i915/gt/intel_rc6.c). See also [host RPS discussion #269](https://github.com/b00t0x/WhateverXe/issues/269).

## G8 observations • December 15, 2026

i7-1185G7, 96 EU, 8086:9A49 rev 01, macOS 26.7.2, WhateverXe 0.8.6 lineage and Graphics 0.4.5, Apple host scheduling, AC power. Both columns use the same local v2 release binary and media gating. Local recovery, recorder and compute patches were held constant. The public port omits the later G8-specific changes and has only been built and CPU-tested. It has not been booted on hardware.

| Workload | wexgt=2 | wexgt=3 |
|---|---:|---:|
| Quiet desktop, requested | 1350 MHz | 100 MHz in 28/30 samples |
| Moving translucent windows, GPU power at 60 fps | 1.25–1.29 W | 0.9–1.1 W |
| HEVC playback, GPU power at 60 fps | 2.1 W | 0.8 W |
| Rested 3D runs, fps | 150 / 160 | 188 / 161 |
| Rested compute runs, jobs/s | 203 / 211 | 203 / 200 |
| Short 3D jobs, 15% duty, jobs/s | 21.3 | 13.9 |

The short-job time rose from 7.1 to 10.8 ms, consistent with ramp-up overhead. Excluded two full-load runs with a competing CPU workload. These are small samples. Requested MHz does not measure idle power or actual frequency. GPU power does not measure battery runtime. Playback here is decoding.

Daily use has felt smooth overall. One WindowServer reset occurred soon after enabling scaling. Similar resets predate this work and the clock immediately before the stall was not captured. Separately, rare brief lower-screen glitches were observed. No causal link to scaling has been established for either symptom.

## Reproduce and roll back

1. For experienced Tiger Lake GT2 testers already using a compatible host-scheduled 0.8.6 setup. Kernel changes can hang the display or prevent boot. Have a tested recovery boot entry and a complete backup. Skip this trial on other GPU generations, GuC scheduling or an incompatible Graphics stack.
2. Check out this branch. Follow the [build prerequisites](../README.md#build-and-test) with MacKernelSDK and Lilu development files. Run the commands below. The release build and 12 selected CPU tests passed here. These checks model the controller and register access, and cannot validate a machine's power behavior.

       python3 tools/test.py --only 'tgl_gtclock*' --only boot_arguments --only 'tgl_csb*' --only 'tgl_hang*' --only tgl_recovery --only tgl_stampfix
       python3 tools/build.py --release

3. Use the built WhateverXe.kext on a separate test EFI. Keep the rest of the stack fixed. This branch inherits earlier experimental changes. First check basic display, sleep and wake with no wexgt argument. Never stack multiple wexgt arguments.
4. For the comparison above, boot with **wexgt=2** (media gating only), then **wexgt=3** (same gating plus scaling). Other independent modes are **wexgt=4** for observation alone and **wexgt=1** for scaling alone. Omission disables the clock experiment.
5. Run `python3 community/clock.py` after login and during normal activity. It prints a local snapshot only. Confirm the selected mode, active scaling and media readback where applicable. A missing frequency sample can occur while asleep. Compare the same power source, workload, display settings, thermals and recorder flags. Repeat in reverse order where practical.
6. Stop on corruption, a hang, failed wake, unexpected reset or failed checks. Boot the known-good EFI and restore the previous kext and boot arguments together. Restart and verify. Removing wexgt alone leaves the inherited test branch installed.

Please share GPU ID and revision, macOS and Graphics versions, scheduler, mode, power source, comparable workload results, counter changes and any regressions. Remove identifiers. Please keep private logs and full EFI folders off the public thread.

## Intel license for the adapted i915 logic

MIT License

Copyright (c) 2019 Intel Corporation

Permission is hereby granted, free of charge, to any person obtaining a
copy of this software and associated documentation files (the "Software"),
to deal in the Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, sublicense,
and/or sell copies of the Software, and to permit persons to whom the
Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
