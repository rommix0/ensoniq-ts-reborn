# Changelog

What changed in each release of TS Reborn. Issue numbers are on
[GitHub](https://github.com/rommix0/ensoniq-ts-reborn/issues); the letter-and-number ids (A137, T31) are entries in
[docs/decisions.md](docs/decisions.md).

## 1.3.0 (2026-12-25)

### Added

- **EPS and ASR instruments** (`.EFE` and `.EFA` files) in the disk drive: one, or several chosen or dropped together,
  goes in as a new disk, and loads as a sampled sound (TYPE=SAMPLEDSND). Before, a dropped one went in with no error and
  the TS showed `*NO-FILES*`. Files the TS cannot load (EPS and ASR songs, banks, sequences and OS files) are refused
  with the reason, and Save Disk Image As... never writes over an `.EFE` or `.EFA`. (T37, A146)

### Changed

- **The release folders no longer hold the ROMs**, which are Ensoniq's: put your own in a `roms` folder beside the
  program, or choose their folder in Settings. If you update by replacing an older VST3, the ROMs that were inside it
  go with it, so keep a copy of them first. (A126, A149)
- **The TS-10 and TS-12 logos on the panel are larger**, filling the space the Ensoniq badge left. (A149)

### Removed

- The Ensoniq badge on the panel. (A149)

## 1.2.0 (2026-12-15)

### Changed

- **Less CPU**: the emulation takes about 30% less processor time, idle and playing, with the same output to the last
  bit. (#16, A148, E35)

### Fixed

- **Giebler files that were cut short** (a dump of a disk with read errors, for instance) are still refused, but the
  message now says so, with the number of blocks the file should hold and the number it has. (#14, T21)

## 1.1.2 (2026-12-13)

### Added

- **Giebler `.EFT` files** in the disk drive: one file, or several chosen or dropped together, goes in as a new
  TS disk holding them. Save Disk Image As... keeps it as a disk image; the `.EFT` files are never written. (#14,
  T36, A146)
- **The SQX-70 sequence expander** in every machine: 97,311 sequencer events in place of 31,775, as the TS-10 and
  TS-12 kit. The size is set at a cold start, so an existing memory keeps its sequences and its size; save them to
  disk, then use Erase memory... or the TS's own reset (hold PRESETS, press the first soft button) to get the larger
  memory. Large sequence files from a TS with the kit, which said "FILE TOO LARGE TO LOAD", now load, and SysEx
  messages up to 1 MB (a full sequencer dump is 768 KB) cross MIDI in and out. (#15, A147)

### Fixed

- **MIDI out with large host buffers**: the TS's MIDI out is collected as the machine runs, not once per audio block,
  so a block longer than 82 ms (a 4096-sample buffer, an offline bounce) no longer loses part of a long SysEx reply. (A2)
- **A sound change from the host during incoming SysEx** waits for the SysEx to end instead of cutting into it. (A105)
- **HFE images of more than 128 cylinders** were saved with the track list over track 0's first bytes; they are now
  written whole. An HFE file with a damaged sector ID is refused instead of opening with that sector blank. (T30)
- **Save Disk Image As...** refuses a `.eft` name, so it never writes a disk image over a `.EFT` file; dropping
  several files that are not all `.EFT` names the one that is not. (A146)
- A host that prepares the plugin with no sample rate gets silence instead of a hang; a state load from a host thread
  while the timer runs can no longer reach a stopped machine.
- Disk and CD labels padded with NULs in front are trimmed, so one disk is not recorded as two. (A131)
- `tsemu` refuses negative and out-of-range numbers and `--save-disk` without `--disk`, and opens a CD image whose
  path is not plain ASCII.

## 1.1.1 (2026-12-03)

### Added

- **ASIO** in the Windows Standalone, with Steinberg's ASIO SDK (downloaded at the first configure, GPLv3 option).
  From the masonasons fork. (A143)
- **Audio Unit on macOS**, for Logic and GarageBand, and a macOS release folder from `tools/dist.sh` with the ROMs
  inside each bundle. A `roms` folder beside `TS Reborn.app` is found too. From the masonasons fork. (A144)

### Fixed

- **SysEx of 64 KB or more** now leaves and enters the Standalone. A program BankSet (U0, U1, ALL), a full
  sequencer dump and any other message over 65,535 bytes was dropped without a word, both ways. (A145)

## 1.1.0 (2026-11-27)

### Added

- **The TS-12.** A second model, chosen on the settings page: 76 keys, channel pressure, and its own OS v3.10 pair,
  which ships with the other ROMs. Each model keeps its own memory and ROM folder, and the panel shows the TS-12
  logo when it runs. (T31, T32, A137, A140)
- **macOS.** The Standalone builds on macOS, arm64 and x64, with its icon. Contributed by tymcode (pull request #8).
  (A132)
- **MIDI out.** The OS's MIDI out reaches the VST3's MIDI output and the Standalone's MIDI output device, so editors
  and librarians get its replies. (issue #7, A133)
- **Long sysex.** Sysex messages up to 512 KB go into MIDI IN whole. (issue #7, A101)
- **8 MB sample RAM**, on in the app. (issues #2 and #5, T4, A135)
- **HFE disk images**, and super disks of up to 255 cylinders. (T30)
- **.syx files** go into MIDI IN from the drive menu or by dropping them on the panel. (A136)
- **Sliding keyboard.** A toggle slides the on-screen keyboard out and in; the window follows, and the setting is
  kept. (A139)
- **Power cycle.** On the settings page: restarts the instrument as if switched off and on, keeping its memory.
  (issue #9, A138)
- **The Standalone keeps its sampled sounds and controls** between runs. (issue #9, A138)
- **The display in the Ensoniq VFD font** (SIL Open Font License, credited in the README). The app's own messages
  are in capitals, as the OS's are. (A141)
- **A step-by-step build guide**, [docs/building.md](docs/building.md). (issue #3)
- **Program details.** The author, copyright, project page and contact e-mail are in the program's version
  information and the VST3's vendor fields. (A142)

### Fixed

- No more constant DC at the outputs when the instrument is idle: the outputs are AC-coupled, as the real ones are.
  (issue #6, A134)
- General MIDI names its sounds: the upper half of the OS's low ROM was mapped at the wrong address. (issue #9, T2)
- The TS-12's panel buttons do what they say. (T32)
- Moving the mod wheel no longer crackles on patches whose effect it controls, such as WHL-DDL-BEL. (T33, E34)
- Choosing a new memory file in the Standalone keeps the media it has loaded; choosing an existing file still clears
  them. (A138)
- Holding Space on the keyboard toggle hides or shows the keyboard once, not once per key repeat. (A139)
- The release scripts pick the newest Visual Studio, and the JUCE download works in deep folders. (issue #3)

## 1.0.0 (2026-11-16)

The first release: the TS-10 running its own OS v3.10 in a Standalone app and a VST3 for Windows x64 and Linux x64,
with the front panel drawn and playable, the floppy drive, SCSI and CD-ROM, and the eight ROMs in the release
folder.
