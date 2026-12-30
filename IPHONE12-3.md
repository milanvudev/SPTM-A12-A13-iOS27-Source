# Dopamine for iPhone 11 Pro (iPhone12,3), iOS 27.2 (24B119)

Branch `iphone12,3-27.2`, based on tqmane/Dopamine `4.x` at `0be1062`.
Kernel exploit: Terminus. SPTM bypass: momentarius (A13 GPU). Semi-untethered: rerun the app after every full reboot.

Tested on one device: iPhone12,3, 24B119, xnu-13432.42.3. The 27.2.1 build (24B156) shares the kernel and uses the same profile, but was not run.

## Build

```sh
THEOS=/path/to/theos IDENTITY=<codesign identity> PROFILE=/path/embedded.mobileprovision \
TEAM=<team id> scripts/build-iphone12-3.sh
```

Needs Xcode with the iOS 27 SDK, Theos, `ldid`, `dpkg-deb`, the `trustcache` tool on `PATH`, and the two Procursus bootstrap archives in `Application/Dopamine/Resources/` (`bootstrap_1800.tar.zst`, `bootstrap_1900.tar.zst`). Output is `release/Dopamine.app`.

## Install and run

```sh
xcrun devicectl device install app --device <UDID> --timeout 120 release/Dopamine.app
```

Open the app and press Jailbreak. Leave the phone alone until it resprings; a run takes about a minute.

If the app reports that the SPTM bypass did not land, press Jailbreak again or reopen the app. A reboot is not needed.

Automated run, no taps:

```sh
xcrun devicectl device process launch --console --terminate-existing --timeout 900 --device <UDID> com.sijan.lab.dopamine24b119 --lab-auto-jailbreak
```

Other switches: `--lab-pre-reboot-exec '<sh command>'` runs a root command during the jailbreak, before the userspace reboot. `--lab-root-exec '<sh command>'` runs one on an already jailbroken phone. Environment `LAB_FORCE_BYPASS_TIMEOUT=1` makes the bypass give up at once, to test the failure path.

## What differs from upstream

Exploit:
- Terminus accepts 24B119 on iPhone12,3 and uses the `iphone12,3-24B156` profile.
- The H12 read gate takes its count from `relay + 0xb0`. The stock offset lands on a live counter.
- Socket carrier targets for iPhone12,3. Its setup reads use the bulk read session (2 s instead of about 5 min).
- No log entry per socket read or write. Each was a synced file append; the bypass makes about 10,000 reads.
- momentarius finds the GPU TTBR page through a kernel alias found by walking the page tables. `vm_map` bounds at the old offsets are not used.
- The PTE wait is bounded: up to 20 GPU power cycles, 126 s.
- A failed bypass restores the IOSurface range lists before giving up, so the kernel does not panic when the app exits.

App:
- iOS 27 hashes credential contents. The app snapshots its credential before editing it and restores it byte for byte, checked by recomputing the hash.
- The userspace reboot helper is started while the app is still elevated and released after the credential is restored.
- Finalize runs off the main thread. The screen stays awake during a run.

BaseBin:
- jbserver never edits a credential in place. It points the process at launchd's credential with counted references and points it back.
- `cs_allow_invalid` skips the raw `task` and `vm_map` flag writes on iOS 27 (layouts not verified for xnu-13432).
- dyldhook does not message launchd about sealed system files from processes that have not checked in.
- `uicache` registers apps through the call that still exists on iOS 27; lsd grants it the one entitlement that call needs.
- Main executables under the jailbreak root that are signed ad hoc without `CS_ADHOC` get the flag set before launch.

## Known limits

- The bypass lands on a random GPU power cycle. It has not missed with the 20-cycle cap, but it can.
- `root_steal_ucred` still lends the kernel credential to `jbctl`, as upstream does.
- Upstream commits after `0be1062` are not merged. They target another build (24A446) and are still changing.

## Sileo on iOS 27

Sileo 2.5.1 needs two fixes to run root commands on a rootless iOS 27 install. The app applies both during finalize, only to the exact 2.5.1 build:

- `giveMeRoot` checks the app path on the sealed system volume. The bundled helper checks `/var/jb/Applications/Sileo.app/Sileo` instead (`scripts/patch-sileo-helper.c`).
- The persona-based root spawn fails with EPERM. The bundled executable uses Sileo's own `giveMeRoot` fallback (`scripts/patch-sileo-persona.c`).

The app also installs the bundled `dhinakg-keyring` package for the ElleKit source, keeps an existing APT sources file, and makes Sileo's package-list cache owned by `mobile`.

Root SSH from a Mac terminal is described in [SSH.md](SSH.md).
