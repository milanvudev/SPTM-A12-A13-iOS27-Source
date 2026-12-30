# SPTM Source Bundle

A reference source excerpt from a Dopamine 3.x tree, focused on **PPL/SPTM**-related components, jailbreak environment detection, and selected kernel primitives used by Dopamine.

> **Important:** This is a source excerpt for reading and architecture research. It is **not a complete jailbreak**, not a standalone build, and does not contain a new SPTM bypass for A14 devices running iOS 27.

## What is this bundle for?

The bundle makes it easier to study how Dopamine:

- Detects whether a device uses SPTM/TXM or PPL only.
- Selects and runs exploits in the PPL/SPTM bypass category.
- Integrates kernel read/write primitives with `libjailbreak`.
- Handles page tables, physical read/write, trust cache data, and system information after a successful bypass.
- Presents PPL/SPTM status in its interface and settings.

It is suitable for reading the source, comparing the A12/A13 architecture with A14 and later, or using the code as a reference while researching Dopamine. It does not produce an IPA and cannot be installed directly on an iPhone.

## Main contents

### Environment detection and jailbreak orchestration

- `Application/Dopamine/Jailbreak/DOEnvironmentManager.h`
- `Application/Dopamine/Jailbreak/DOEnvironmentManager.m`
- `Application/Dopamine/Jailbreak/DOJailbreaker.m`

These files contain device and chip detection, SPTM/TXM checks, supported iOS range logic, and jailbreak orchestration.

### Momentarius

Directory:

```text
Application/Dopamine/Exploits/momentarius/
```

Momentarius is a PPL bypass for **A12/A13**. Its `Info.plist` metadata declares only those two device families. Dopamine may use the shared `PPL` exploit category for both PPL and SPTM flows, but that does not mean Momentarius works on A14 or later SPTM devices.

### Titan

Directory:

```text
Application/Dopamine/Exploits/Titan/
```

The bundle contains only part of the Titan source: `titan.m`, `gfx.m`, and `info.h`. It is not independently buildable because headers, metadata, and other Dopamine integration components are missing.

Titan is the PPL/SPTM bypass direction used for newer chips within the older iOS ranges supported by Dopamine. The source in this bundle does not add A14 support on iOS 27.

### Terminus KRW

Directory:

```text
Application/Dopamine/Exploits/Terminus/
```

This section contains kernel read/write code and supporting kernel-acquisition code. Kernel read/write is an important primitive, but on A14 and later devices it is not enough by itself to complete a jailbreak without a corresponding SPTM bypass.

### libjailbreak

Directory:

```text
BaseBin/libjailbreak/src/
```

This is the userspace support layer used after the required primitives are available. It includes kernel handling, address translation, physical read/write, trust cache handling, signatures, and SPTM-related system information.

The “SPTM-aware” functions in `libjailbreak` do not by themselves constitute an SPTM bypass. They primarily provide detection, state management, and jailbreak-environment support after a bypass has already succeeded.

### Interface and localization

The bundle also includes `DOSettingsController.m` and `Localizable.strings` files that reference PPL/SPTM. These files show how Dopamine names and presents the bypass type in its interface.

## Supported scope

Based on the environment-detection logic in the excerpt:

- A12/A13 use the PPL path with Momentarius.
- Arm64e devices without SPTM are listed as supported up to iOS 17.3.1 through the PPL path.
- SPTM devices are listed as supported on iOS 17.0–17.3.1.
- The bundle does **not** declare A14 support on iOS 27.0.1.
- The bundle does **not** contain TrollStore and does not prove the existence of a private A14/iOS 27 SPTM bypass.

Do not simply edit the metadata, CPU family checks, or supported iOS ranges and expect an exploit to work on another chip. PPL on A12/A13 and SPTM/TXM on A14 and later are different protection architectures. Porting requires a bypass primitive suitable for the target hardware and firmware, not just offset changes.

## Source provenance

The bundle was extracted from a user-provided `Dopamine-3.x.zip` during source inspection. Files retain their original Dopamine relative paths. During comparison, 58 of the bundle's 59 files matched the source archive by hash; `README.md` was rewritten to describe the bundle.

The source Dopamine tree is a fork focused on the iPhone 11 Pro (`iPhone12,3`) running iOS 27.2, rather than an unmodified upstream release for every device. Its files therefore should not be assumed to have been validated on other models or iOS versions.

## Limitations

- Not independently buildable.
- Does not contain the complete Dopamine app, BaseBin, bootstrap, or package manager.
- Does not contain the complete Titan source.
- Has not been compiled or runtime-tested as a standalone bundle.
- Is not evidence of an A14/iOS 27 SPTM bypass.
- Should not be tested on a primary device without understanding the primitives, prerequisites, and risk of panics or bootloops.

## License

The Dopamine source in this bundle includes `LICENSE.md`. Preserve copyright notices and follow the applicable license when copying, modifying, or redistributing the code. Some third-party components may use separate licenses; check their included license files before redistribution.

## Summary

`SPTM-Source-Bundle` is reference source material showing how Dopamine organizes PPL/SPTM bypasses, kernel primitives, and `libjailbreak`. Its main value is architectural study and comparison. It is not a complete jailbreak and does not unlock A14 devices running iOS 27.
