# TGL-Test-01 • Unofficial Tiger Lake hang investigation

Independent experiment based on WhateverXe 0.8.6. This kernel extension can cause boot failure, rendering errors, hangs, data loss or sleep problems. Use only on a recoverable test machine with working Tiger Lake 9A49 graphics and Apple host scheduling. No complete EFI or Apple driver is included. This exact build has passed CPU checks only. The earlier suppression prototype still logged two mediaanalysisd GPU resets (801 and 813) with POSH_LRCA zero and switch reason 0x184. A matching switch reason alone cannot identify the stalled operation.

## Compare two boots

1. Back up your working EFI and prepare a separate, tested bootable recovery copy. Verify the download with `shasum -a 256 -c SHA256SUMS` in the download directory. Save work before testing.
2. On a test copy of your existing OpenCore setup replace only EFI/OC/Kexts/WhateverXe.kext with the extracted bundle. Keep the existing enabled Kernel → Add entry, Lilu, Graphics driver and all unrelated settings. Avoid duplicate kexts. No Apple binaries or firmware changes are required.
3. In the existing NVRAM boot-args, keep the same recorder setting on both boots. Add `-wex-recorder` to both for reset counts. Select exactly one mode below. Never enable forced scanline unmask or other new recovery options for this comparison.
4. Reboot after each change. Run `python3 report.py` after login and at the end of each session. The tool reads local counters only. If inactive, check the mode and restore your baseline if the driver is unsupported. Both mode flags together disable the experiment.
5. Repeat comparable workloads on both modes, ideally several days each. Include idle time, browser/Electron use, media analysis and sleep/wake. Stop on a panic, rendering corruption, repeated resets, layout mismatch or failed wake. Boot your recovery copy and restore the original kext and boot arguments, then restart.

| Mode | Boot argument | Expected behavior |
|---|---|---|
| A | `-wex-tgl-posh-count` | Count requests with normal POSH handling. Cleared stays zero. |
| B | `-wex-tgl-no-posh` | Count and suppress requests. Check for cleared flags and sanitized images. |

Requests count render restore calls entering with a POSH flag. They cannot measure executed shaders or prevented hangs. Repeated calls can refer to the same context. Counters reset at boot. Neither mode measures retirement or GPU clocks. The recorder adds overhead. A runtime layout mismatch may occur after a flag was cleared.

## Report results

Reply on your existing relevant issue or the TGL-Test-01 release commit. Include CPU, GPU ID/revision, macOS and Graphics versions, mode, baseline hang rate, hours awake, workloads, sleep cycles, report output and any regressions. For a reset include application, signature, LastContextSwitchReason, POSH_LRCA and POCS_INSTDONE from the .gpuRestart report. Share redacted excerpts only. Omit serials, UUIDs, personal paths and full EFI files. Clean sessions are useful too.

## Credits and source

Based on [b00t0x/WhateverXe](https://github.com/b00t0x/WhateverXe) at 30f6604 with the community recorder branch and [SaqibAlMalik’s no-POSH implementation](https://github.com/SaqibAlMalik/WhateverXe/commit/e0aff60038de42520c078d833e0138a50cde2495), derived from NootedGreen xe/noposh. Thanks to the [#267 testers](https://github.com/b00t0x/WhateverXe/issues/267#issuecomment-7624652531). See LICENSE.txt. Source is attached to the TGL-Test-01 tag. Build from the source root with the project dependencies and `python3 tools/build.py --release`.
