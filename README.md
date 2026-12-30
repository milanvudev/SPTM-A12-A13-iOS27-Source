# SPTM A12/A13 iOS 27 Source

Kernel exploit, kernel read/write (KRW), and PPL/SPTM research source for **A12/A13 devices on iOS 27**, maintained by **MilanVu**.

This project brings together the Terminus kernel exploit and KRW primitive, Momentarius PPL bypass components, Titan reference code, jailbreak environment detection, and the supporting `libjailbreak` layer.

> **Important:** This repository is intended for research and architecture study. It is **not a complete jailbreak**, not a standalone build, and does not provide an SPTM bypass for A14 or later devices running iOS 27.

## Exploit flow

```text
Terminus kernel exploit
        ↓
Kernel read/write primitive
        ↓
Momentarius PPL bypass
        ↓
libjailbreak physical read/write and trust cache setup
```

## What's included

- Terminus kernel exploit and KRW implementation.
- KASLR slide and leak handling.
- Device and firmware target profiles.
- KRW transport, HWX layout, and conformance checks.
- Momentarius PPL bypass source for A12/A13.
- Titan PPL/SPTM reference components.
- SPTM/TXM and PPL environment detection.
- `libjailbreak` kernel, physical read/write, translation, signature, and trust cache support.
- Interface settings and localization resources related to PPL/SPTM status.

## Repository layout

```text
Application/Dopamine/
├── Exploits/
│   ├── Terminus/       Kernel exploit and KRW
│   ├── momentarius/    A12/A13 PPL bypass
│   └── Titan/          PPL/SPTM reference components
├── Jailbreak/          Environment detection and orchestration
└── UI/                 Settings interface

BaseBin/
├── libjailbreak/       Kernel and physical read/write support
└── launchdhook/        Jailbreak server and launchd integration
```

## Main components

### Terminus kernel exploit and KRW

```text
Application/Dopamine/Exploits/Terminus/
```

Terminus is the kernel-exploit and kernel read/write component used before the PPL bypass stage on A12/A13. The included source covers the exploit entry point, KASLR handling, target profiles, transport, HWX layout, conformance checks, and the public KRW API.

Key files:

- `Terminus.m` — exploit entry point and integration.
- `krw/krw.m` — core kernel-exploit and primitive implementation.
- `krw/krw_api.m` — stable KRW API, including `krw_kreadbuf`, `krw_kwritebuf`, and exact 64-bit write helpers.
- `krw/transport.m` — KRW transport layer.
- `krw/target_profile.m` — device and firmware target profiles.
- `krw/hwx_layout.m` — HWX layout handling.
- `kaslr/kaslr_slide.c` and `kaslr/leak.c` — KASLR slide and leak support.
- `third_party/libgrabkernel2/` — kernel acquisition support.
- `third_party/partial/` — partial kernel-related support code.

Kernel read/write is an important primitive, but on A14 and later devices it is not enough by itself to complete a jailbreak without a corresponding SPTM bypass.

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

### Environment detection and orchestration

- `Application/Dopamine/Jailbreak/DOEnvironmentManager.h`
- `Application/Dopamine/Jailbreak/DOEnvironmentManager.m`
- `Application/Dopamine/Jailbreak/DOJailbreaker.m`

These files contain device and chip detection, SPTM/TXM checks, supported iOS range logic, and jailbreak orchestration.

### libjailbreak

```text
BaseBin/libjailbreak/src/
```

`libjailbreak` is the userspace support layer used after the required primitives are available. It includes kernel handling, address translation, physical read/write, trust cache handling, signatures, and SPTM-related system information.

The SPTM-aware functions in `libjailbreak` do not by themselves constitute an SPTM bypass. They primarily provide detection, state management, and jailbreak-environment support after a bypass has already succeeded.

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

## Security

Please read [`SECURITY.md`](SECURITY.md) before opening an issue. Do not post serial numbers, IMEI values, signing certificates, provisioning profiles, passwords, tokens, or other credentials.

## License

The main project license is the MIT License. See [`LICENSE.md`](LICENSE.md) for the full license text and copyright notice.

Some components include their own license files and remain subject to those terms. In particular, the Terminus component includes [`Application/Dopamine/Exploits/Terminus/LICENSE.txt`](Application/Dopamine/Exploits/Terminus/LICENSE.txt), and third-party components under `third_party/` include their respective licenses. Preserve all copyright and license notices when copying, modifying, or redistributing the code.

## Acknowledgements

Special thanks to [sijan2](https://github.com/sijan2) for the research, development work, and contributions that helped make this project possible. Thank you also to the Dopamine contributors and everyone in the jailbreak research community who continues to share knowledge and push iOS research forward.
