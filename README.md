![](panel.png)

# Ensoniq TS Reborn

This emulator was created by Anthony C. Bartman (@rommix0) with the assistance of Claude Opus 5.5. If you find any issues, please leave an issue or do a pull request.

**Demo video:** [TS Reborn on YouTube](https://youtu.be/DwLcWf7qbm8).

An emulator of the Ensoniq TS-10 (1993), the Performance/Composition Synthesizer. The TS-12 runs as a second model (a 76-key keyboard with channel pressure, its own OS v3.10). It runs the instrument's own operating system, OS v3.10, from your ROM files on an emulated machine: a 68000-class CPU, the ES5506 OTTO wave chip, the ES5510 ESP effects chip and the 68681 DUART. Every screen, sound and effect comes from the original firmware, unmodified, played from a MIDI keyboard in a Standalone app or a VST3 instrument named "TS Reborn". It follows the method of [KS-32 Reborn](https://github.com/rommix0/ensoniq-ks32-reborn).

**Status:** version 1.3.0 (see [CHANGELOG.md](CHANGELOG.md)). The TS-10 and TS-12 machines run the unmodified OS v3.10 in a Standalone app and a VST3 instrument, "TS Reborn", with the front panel drawn and playable (Windows x64, Linux x64 and macOS, where it is an Audio Unit too; the Windows Standalone plays through ASIO drivers as well; see [docs/tsapp.md](docs/tsapp.md), named `APP-GUIDE.md` in a release folder).

The floppy drive works: the OS reads and writes disk images (raw `.img`, `.gkh`, Giebler `.ede`/`.eda`, HxC `.hfe` including 255-cylinder super disks) of its own and of the ASR-10 and EPS families, from the drive on the panel or `tsemu --disk`. The SP-4 SCSI board adds a CD-ROM drive at ID 4 (`.iso` or `.cue` images, read-only, in the app and `tsemu --cd`). VST3 projects can reload sampled sounds without needing to reload from the original disk images. `.syx` files (sound, preset and sequence dumps) can be sent from the disk drive's menu or dropped on the panel. `tsemu` boots the machine headless, renders a MIDI file to WAV and measures its speed.

The checks only a person can do (sound, the panel, the drives, a DAW) were done by the user for Plans 4 and 5 on 2026-11-15 and for Plan 7 on 2026-11-16 ([docs/verification-plan7.md](docs/verification-plan7.md)). The release scripts build a ready-to-use folder (below). The design is [docs/design/2026-11-13-ts-emulator-design.md](docs/design/2026-11-13-ts-emulator-design.md).

**Two buttons at once** (the TS's two-finger shortcuts, such as holding a Bank button while pressing a soft button): right-click or Shift-click a panel button to latch it down, press the other button, then click the latched one to release it.

## The release folder

The [GitHub releases](https://github.com/rommix0/ensoniq-ts-reborn/releases) have Windows and Linux builds only. There is no macOS download: on a Mac, build it yourself ([docs/building.md](docs/building.md)).

`tools\dist.ps1` (Windows) and `tools/dist.sh` (Linux, macOS) build TS Reborn and write `dist/TS Reborn-1.3.0` (Linux: `-linux`, macOS: `-macos`): the program, the `TS Reborn.vst3` package, this README with its panel picture, the license, the changelog and the app guide. It holds no ROMs: you supply your own (below).

On Windows it needs nothing installed: run the program, or copy `TS Reborn.vst3` to `C:\Program Files\Common Files\VST3`.

**Adding your ROMs:** make a folder named `roms` beside the program with your own files in it, named and laid out as in [the table below](#the-roms), or keep them anywhere and pick the folder with the gear on the panel, **Choose folder...**. The Standalone and the VST3 share the setting, so once is enough.

The macOS folder, which you build yourself with `tools/dist.sh`, has `TS Reborn.app`, `TS Reborn.vst3` and `TS Reborn.component` (the AU). Copy `TS Reborn.vst3` to `~/Library/Audio/Plug-Ins/VST3` and `TS Reborn.component` to `~/Library/Audio/Plug-Ins/Components`. It is signed ad hoc only, not notarized: if you move it to another Mac and macOS blocks it, see the app guide.

The Linux folder (built on Ubuntu 24.04) needs glibc 2.38 or later (Ubuntu 24.04, Debian 13, Fedora 39 and newer) and the ALSA, fontconfig and freetype libraries a desktop system has; copy `TS Reborn.vst3` to `~/.vst3`.

## The ROMs

The ROMs are Ensoniq's copyrighted firmware and samples and are not in this repository or in the releases: put your own dumps in `roms/` (see [roms/README.txt](roms/README.txt)). The app loads six per model, the four wave ROMs and that model's OS pair:

| File                                           | Size      | What it is                           |
| ---------------------------------------------- | --------- | ------------------------------------ |
| `os/ts10_310h.bin`                             | 256 KB    | OS v3.10, high byte (even addresses) |
| `os/ts10_310l.bin`                             | 512 KB    | OS v3.10, low byte (odd addresses)   |
| `os/ts12_310h.bin`                             | 256 KB    | TS-12 OS v3.10, high byte            |
| `os/ts12_310l.bin`                             | 512 KB    | TS-12 OS v3.10, low byte             |
| `waves/901401_u41.bin`, `waves/901402_u45.bin` | 2 MB each | Wave ROMs                            |
| `waves/901301_u43.bin`, `waves/901302_u46.bin` | 1 MB each | Wave ROMs                            |

## Building

**New to this? Follow [docs/building.md](docs/building.md)**: step by step, from installing Visual Studio to a
working `TS Reborn.exe` and VST3 (Windows, Linux and macOS).

For developers: the commands below build only the emulator core and its tests (CMake 3.20 or later, and either
Visual Studio 2022 or MinGW-w64 with Ninja). The app is built with `-DENS_BUILD_APP=ON`; see
[docs/tsapp.md](docs/tsapp.md#building).

```powershell
cmake -S . -B build-msvc -G "Visual Studio 17 2022" -A x64
cmake --build build-msvc --config Release
ctest --test-dir build-msvc -C Release --output-on-failure
```

## License

Copyright (C) 2026 Anthony C. Bartman (@rommix0)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by the Free Software Foundation, either version 3 of the license, or (at your option) any later version. It is distributed WITHOUT ANY WARRANTY; see [LICENSE](LICENSE) for the full text.

Ensoniq, TS-10 and TS-12 are trademarks of their respective owners. This project is not affiliated with or endorsed by them. The ROMs are not covered by this license.

The display uses the Ensoniq VFD font by tymcode ([ensoniq-vfd-font](https://github.com/tymcode/ensoniq-vfd-font)), under the SIL Open Font License 1.1: [app/resources/fonts/OFL.txt](app/resources/fonts/OFL.txt), `OFL-EnsoniqVFD.txt` in a release folder and in the VST3 package's `Contents/Resources`. As the font's README says, its characters beyond those checked against the hardware (lowercase among them) follow the one-cell 14-segment set of [LCD14](https://github.com/ctrlcctrlv/lcd-font), SIL Open Font License 1.1, Copyright 2015 Fredrick Brennan.

The Windows Standalone includes ASIO support built with the Steinberg ASIO SDK 2.3.4, used under its GPLv3 licence option. ASIO support and the Audio Unit were contributed by the [masonasons fork](https://github.com/masonasons/ensoniq-ts-reborn).
