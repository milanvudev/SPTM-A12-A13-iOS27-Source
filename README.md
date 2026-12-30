# SPTM A12/A13 iOS 27 Source

SPTM/PPL research source for **A12/A13 devices on iOS 27**, maintained by **MilanVu**.

This project focuses on the Terminus kernel exploit and kernel read/write (KRW) primitive, PPL/SPTM-related components, jailbreak environment detection, and the supporting `libjailbreak` layer.

> **Important:** This repository is intended for research and architecture study. It is **not a complete jailbreak**, not a standalone build, and does not provide an SPTM bypass for A14 or later devices running iOS 27.

## Overview

The source covers:

- The Terminus kernel exploit, KASLR slide handling, target profiles, transport layer, and KRW API.
- Detection of SPTM/TXM and PPL-only environments.
- Selection and execution of PPL/SPTM bypass components.
- Integration between kernel read/write primitives and `libjailbreak`.
- Page-table handling, physical read/write, trust cache data, and system information.
- PPL/SPTM status handling in the interface and settings.

It is suitable for studying the A12/A13 implementation, comparing it with A14 and later architectures, and researching the surrounding jailbreak components. It does not produce an IPA and cannot be installed directly on an iPhone.

## Main components

### Environment detection and jailbreak orchestration

- `Application/Dopamine/Jailbreak/DOEnvironmentManager.h`
- `Application/Dopamine/Jailbreak/DOEnvironmentManager.m`
- `Application/Dopamine/Jailbreak/DOJailbreaker.m`

These files contain device and chip detection, SPTM/TXM checks, supported iOS range logic, and jailbreak orchestration.

### Momentarius

```text
Application/Dopamine/Exploits/momentarius/
```

Momentarius is the PPL bypass component for **A12/A13**. Its `Info.plist` metadata declares only those two device families. The shared `PPL` exploit category does not mean Momentarius works on A14 or later SPTM devices.

### Titan

```text
Application/Dopamine/Exploits/Titan/
```

This directory contains the Titan reference components included in this project: `titan.m`, `gfx.m`, and `info.h`. Titan relates to PPL/SPTM handling on newer chips within older supported iOS ranges. It does not add A14 support on iOS 27.

### Terminus kernel exploit and KRW

```text
Application/Dopamine/Exploits/Terminus/
```

Terminus is the kernel-exploit and kernel read/write component used before the PPL bypass stage on A12/A13. The included source covers the exploit entry point, KASLR slide and leak handling, target profiles, transport, HWX layout, conformance checks, and the public KRW API.

Key files include:

- `Terminus.m` — exploit entry point and integration.
- `krw/krw.m` — core kernel-exploit and primitive implementation.
- `krw/krw_api.m` — stable KRW API, including `krw_kreadbuf`, `krw_kwritebuf`, and exact 64-bit write helpers.
- `krw/transport.m` — KRW transport layer.
- `krw/target_profile.m` — device and firmware target profiles.
- `krw/hwx_layout.m` — HWX layout handling.
- `kaslr/kaslr_slide.c` and `kaslr/leak.c` — KASLR slide and leak support.
- `third_party/libgrabkernel2/` — kernel acquisition support.
- `third_party/partial/` — partial kernel-related support code.

The high-level A12/A13 flow is:

```text
Terminus kernel exploit
        ↓
Kernel read/write primitive
        ↓
Momentarius PPL bypass
        ↓
libjailbreak physical read/write and trust cache setup
```

Kernel read/write is an important primitive, but on A14 and later devices it is not enough by itself to complete a jailbreak without a corresponding SPTM bypass.

### libjailbreak

```text
BaseBin/libjailbreak/src/
```

`libjailbreak` is the userspace support layer used after the required primitives are available. It includes kernel handling, address translation, physical read/write, trust cache handling, signatures, and SPTM-related system information.

The SPTM-aware functions in `libjailbreak` do not by themselves constitute an SPTM bypass. They primarily provide detection, state management, and jailbreak-environment support after a bypass has already succeeded.

### Interface and localization

The project also includes `DOSettingsController.m` and `Localizable.strings` files that reference PPL/SPTM status in the interface.

## Supported scope

Based on the environment-detection logic:

- A12/A13 use the PPL path with Momentarius.
- Arm64e devices without SPTM are listed as supported up to iOS 17.3.1 through the PPL path.
- SPTM devices are listed as supported on iOS 17.0–17.3.1.
- This project does **not** declare A14 support on iOS 27.0.1.
- This project does **not** contain TrollStore or a private A14/iOS 27 SPTM bypass.

Do not simply edit metadata, CPU family checks, or supported iOS ranges and expect an exploit to work on another chip. PPL on A12/A13 and SPTM/TXM on A14 and later are different protection architectures. Porting requires a bypass primitive suitable for the target hardware and firmware, not just offset changes.

## Limitations

- Not independently buildable.
- Does not include the binary `.hwx` resource templates used by the complete Terminus implementation.
- Does not contain a complete jailbreak application, BaseBin, bootstrap, or package manager.
- Does not contain the complete Titan implementation.
- Has not been compiled or runtime-tested as a standalone project.
- Is not evidence of an A14/iOS 27 SPTM bypass.
- Should not be tested on a primary device without understanding the primitives, prerequisites, and risk of panics or bootloops.

## License

This project is distributed under the MIT License. See [`LICENSE.md`](LICENSE.md) for the full license text and copyright notice. Preserve the copyright and license notices when copying, modifying, or redistributing the code. Third-party components may be subject to their own licenses.

## Summary

`SPTM-A12-A13-iOS27-Source` is a research project covering PPL/SPTM components, kernel primitives, and `libjailbreak` for A12/A13 devices on iOS 27. It is not a complete jailbreak and does not unlock A14 devices running iOS 27.

## Acknowledgements

Special thanks to [sijan2](https://github.com/sijan2) for the research, development work, and contributions that helped make this project possible. Thank you also to the Dopamine contributors and everyone in the jailbreak research community who continues to share knowledge and push iOS research forward.
