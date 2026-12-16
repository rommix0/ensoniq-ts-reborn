# TS Reborn app: the emulated TS-10 with its front panel

TS Reborn runs the user's TS-10 OS ROM (v3.10) on the emulated machine of Plan 3 (`docs/ts-hardware-interface.md`) and draws the instrument's front panel around it: the 2 x 40 display, the LEDs, every button, the Volume and Data Entry sliders, the two wheels, the two patch buttons and the 61 keys. The firmware drives the display and the LEDs and reads the controls, so every screen is the firmware's own. The app plays from a MIDI keyboard and from the on-screen keys.

It is built from the same code as a Standalone program (`TS Reborn.exe` on Windows, `TS Reborn.app` on macOS) and a VST3 instrument (`TS Reborn.vst3`), and on macOS also an Audio Unit (`TS Reborn.component`, A144). Windows x64 (MSVC), Linux x64 (GCC) and macOS arm64/x64 (Apple clang).

The design is `docs/design/2026-11-13-ts-emulator-design.md`, the decisions are `A100` to `A126` in `docs/decisions.md` (`# App`), and the verification report is `docs/verification-plan6.md`.

## Building

The app is behind the CMake option `ENS_BUILD_APP` (default OFF), so the default builds (`build/`, `build-msvc/`) never need JUCE.

```powershell
cmake -S . -B build-app -G "Visual Studio 17 2022" -A x64 -DENS_BUILD_APP=ON
cmake --build build-app --config Release --target TSReborn_Standalone TSReborn_VST3 TSReborn_AppTests
```

On Linux (JUCE needs the usual X11, ALSA, freetype and fontconfig development packages):

```bash
cmake -S . -B build-linux-app -G Ninja -DCMAKE_BUILD_TYPE=Release -DENS_BUILD_APP=ON
cmake --build build-linux-app --target TSReborn_Standalone TSReborn_VST3 TSReborn_AppTests
```

On macOS (Apple clang; Xcode's command-line tools supply the compiler, Unix Makefiles need no Ninja):

```bash
cmake -S . -B build-mac-app -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DENS_BUILD_APP=ON
cmake --build build-mac-app --target TSReborn_Standalone TSReborn_VST3 TSReborn_AU
```

- The first configure fetches JUCE 8.0.16-security (git, about 150 MB) into `build-app/_deps`, so git and a network connection are needed once per build folder. To use a JUCE checkout you already have, add `-DFETCHCONTENT_SOURCE_DIR_JUCE=<path to juce-src>`; nothing is fetched then.
- A build folder configured with a JUCE checkout that has since been deleted stops at configure ("Manually specified source directory is missing"). Configure it again with `-U FETCHCONTENT_SOURCE_DIR_JUCE` after deleting its `_deps/juce-build`, `_deps/juce-subbuild` and `vst3_helpers` folders (build outputs only); CMake then fetches JUCE itself.
- **ASIO** (A143, Windows): the Standalone offers ASIO drivers when Steinberg's ASIO SDK is found at `TSR_ASIO_SDK_DIR` (default `C:/programs/asiosdk/ASIOSDK`, the folder with `common/asio.h`) or in `misc/ASIOSDK` in the repository; without either the configure downloads ASIO SDK 2.3.4 from Steinberg. `-DTSR_ASIO=OFF` leaves ASIO out; `tools\dist.ps1` requires it. The SDK is used under its GPLv3 option.
- `ENS_ROM_DIR` (default: the repository's `roms` folder) is used only by the checks in `TSReborn_AppTests`. The app has no compiled-in ROM path.
- Outputs, Windows: `build-app\app\TSReborn_artefacts\Release\Standalone\TS Reborn.exe` and `...\VST3\TS Reborn.vst3`. Linux: `build-linux-app/app/TSReborn_artefacts/Release/Standalone/TS Reborn` and `.../VST3/TS Reborn.vst3`. macOS: `build-mac-app/app/TSReborn_artefacts/Release/Standalone/TS Reborn.app`, `.../VST3/TS Reborn.vst3` and `.../AU/TS Reborn.component`. The Mac Standalone's icon is `app/resources/AppIcon.iconset` (A132). The build does not install the plugins. Copy the `TS Reborn.vst3` folder to `C:\Program Files\Common Files\VST3` (Linux: `~/.vst3`; macOS: `~/Library/Audio/Plug-Ins/VST3`, and `TS Reborn.component` to `~/Library/Audio/Plug-Ins/Components`).
- Checks: `build-app\app\TSReborn_AppTests_artefacts\Release\TSReborn_AppTests.exe` (Linux: `build-linux-app/app/TSReborn_AppTests_artefacts/Release/TSReborn_AppTests`). They run without a window. They cover the ROM folder and the memory file, the engine's two buses, the host parameters, the state and the memory rules, the disk drive (open, save, write protect, through temp files), and the editor painted offscreen, and they load the built VST3 through JUCE's VST3 host. Without the ROMs the firmware parts skip.

**The release folder** (Plan 6, A126). `powershell -ExecutionPolicy Bypass -File tools\dist.ps1` (Linux, in WSL, and macOS: `tools/dist.sh`) builds the Standalone and the VST3 (and on macOS the AU) in Release in `build-dist` (`build-dist-linux`, `build-dist-mac`), with the C++ runtime linked in on Windows and Linux, and writes `dist\TS Reborn-1.2.0` (`dist/TS Reborn-1.2.0-linux`, `dist/TS Reborn-1.2.0-macos`):

- `TS Reborn.exe` (Linux: `TS Reborn`) and `roms\` with the eight files above, so the Standalone starts on either model.
- `TS Reborn.vst3`, the VST3 package, with the same eight files in `Contents\Resources\roms`. Copy the whole package to `C:\Program Files\Common Files\VST3` (Linux: `~/.vst3`): it finds those ROMs there (A125) without any setup.
- `README.md` with its picture `panel.png`, `LICENSE`, `CHANGELOG.md`, and this guide as `APP-GUIDE.md`.
- On macOS (A144) there is no `roms` folder beside the programs: `TS Reborn.app`, `TS Reborn.vst3` and `TS Reborn.component` each hold the eight files in `Contents/Resources/roms`. Copy `TS Reborn.vst3` to `~/Library/Audio/Plug-Ins/VST3` and `TS Reborn.component` to `~/Library/Audio/Plug-Ins/Components`. The bundles are signed ad hoc only, not with a Developer ID, and not notarized, so macOS refuses a copy downloaded from the internet. Remove the quarantine once: `xattr -dr com.apple.quarantine "TS Reborn.app" "TS Reborn.vst3" "TS Reborn.component"`. Logic and GarageBand list the AU after their next scan; `auval -v aumu Tsrb Tsre` checks it.

The scripts check the eight ROMs (presence and size) before building anything, and replace an older folder of the same version. `-RomFolder` / `--rom-folder` takes them from another folder; `-JuceSource` / `--juce-source` uses a JUCE checkout instead of downloading it. The Windows folder needs nothing installed to run. The Linux folder has libstdc++ linked in but uses the system's glibc (2.38 or later, since it is built on Ubuntu 24.04: Ubuntu 24.04, Debian 13, Fedora 39 and newer) and its ALSA, fontconfig, freetype, libpng, zlib, bzip2, brotli and expat libraries, which a desktop system has. The settings page names the ROM folder in use; a package's own ROMs show as `... (inside the package)`.

**JUCE licence.** JUCE is dual-licensed: AGPLv3, or a commercial JUCE licence. A build of this app links JUCE, so giving the app to anyone else is under the AGPLv3's terms unless you hold a commercial JUCE licence. Building and using it yourself needs neither.

## Model

The settings page has a **Model** row above the ROM folder: TS-10 or TS-12 (A137). A change is stored, the machine restarts on that model's OS and memory file, and the panel redraws at once with the TS-12's 76 keys (E1 to G7) or the TS-10's 61 (C2 to C7); the window keeps its size. The ROM list under it shows the selected model's files. A model whose ROMs are missing still takes effect: the display area reads `ROM MISSING:` and the file's name in capitals (for example `OS/TS12_310H.BIN`; the ROM list keeps the exact name), and the disk and CD you had loaded are held until the ROMs are there.

## First start and the ROMs

The app needs six files per model in one folder (the four wave ROMs and the model's OS pair), laid out as the repository's `roms` folder is:

| File | What it is |
|---|---|
| `os/ts10_310h.bin` (256 KB), `os/ts10_310l.bin` (512 KB; 256 KB is accepted) | TS-10 OS v3.10 |
| `os/ts12_310h.bin` (256 KB), `os/ts12_310l.bin` (512 KB; 256 KB is accepted) | TS-12 OS v3.10 |
| `waves/901401_u41.bin`, `waves/901402_u45.bin` (2 MB each), `waves/901301_u43.bin`, `waves/901302_u46.bin` (1 MB each) | The wave ROMs |

At start the app takes the first of these that holds the model's six files (A125):

1. The folder stored in the settings (chosen in Settings, or stored by 2).
2. A folder named `roms` beside the program. It is stored in the settings, so the other format finds it too.
3. In a package only (the VST3; on macOS also the `.app` and the AU's `.component`): the ROMs inside it, `Contents/Resources/roms` (the release folder puts them there). They are used but not stored, since the package can be moved or removed.
4. In a package only: a folder named `roms` beside the package, stored (A144). On macOS this is where to put them beside `TS Reborn.app`, since the program itself is inside the `.app`.

So a stored folder that has been moved or deleted no longer stops the app when a `roms` folder sits beside it. A folder chosen in Settings still wins.

Otherwise the first start shows a message in place of the display. Click the gear at the top right of the panel, then **Choose folder...** in ROMS. The list marks each file found, missing or the wrong size. When the model's six are good the machine starts. The firmware boots in real time, as the instrument does (next section). If a file is missing or the wrong size, the display area names it, in capitals as the instrument's display shows everything (for example `ROM MISSING:` / `OS/TS10_310H.BIN`; the ROM list shows the exact name). With the ROMs good but no audio device open, it reads `NO AUDIO DEVICE`. Choosing another good folder later restarts the machine and keeps its memory.

## Where the settings and the memory live

The paths are Windows'. On Linux, `%APPDATA%\TS Reborn` is `~/.config/TS Reborn`. On macOS it is `~/Library/Application Support/TS Reborn`.

- **`%APPDATA%\TS Reborn\settings.xml`**: the ROM folder, the memory file and the model (A137). Each change is saved at once. The Standalone and the VST3 share it.
- **`%APPDATA%\TS Reborn\ts-memory.bin`** (the default; **Change...** on the settings page picks another file): the battery memory, 512 KB (the OS RAM and the sequencer expansion RAM, `Machine::ramImage`, T13), so the firmware's settings, edited sounds and sequences survive a restart. It is loaded at start. A file of the wrong size is reported on the settings page and ignored, the machine starts cold, and the first save (on close or after 60 s, once booted) replaces it with the running memory. It is saved on close and every 60 s, but only once the machine has booted (A116). Each save writes `<file>.tmp` and then replaces the file, so a crash in the middle of a save keeps the old image. **Change...** refuses a file in the ROM folder (`ts10_310l.bin` is 512 KB too) and one that cannot be written. A save that fails is reported on the settings page. The TS-12 has its own memory file, `ts12-memory.bin` beside it by default (A116, A137): each file is used, loaded and saved only while its model runs, and a switch of model saves the memory of the model left first.
- **Power cycle...** asks first, then restarts the machine as a TS switched off and on (A138): the memory is kept, sample RAM is empty and no sampled sound is brought back, so the OS asks its AUTO-LOAD question. The disk and CD blocks kept for the next start are dropped too; the disk and CD stay in their drives.
- **Erase memory...** asks first, then writes 512 KB of zeros to the memory file and restarts the machine from it. If the file cannot be written, nothing is erased and the settings page says so.
- **Sequencer memory (A147).** Every machine has the SQX-70 sequence expander, 97 311 events (FREE on the third Sequencer Control page). The OS sizes its sequencer memory at a cold start only: a memory file from an earlier version keeps its 31 775 events and its sequences. To get the larger memory, save the sequences to disk, then reset: **Erase memory...**, or the TS's own reset (hold PRESETS, press the first soft button: "ERASE MEMORY AND REINITIALIZE ?", *YES*), as with the real kit. A full sequencer's SysEx dump (768 KB) crosses MIDI in and out whole. Sequence files from a TS with the kit, such as large 30-SEQ and 60-SEQ files, need it: a stock memory says "FILE TOO LARGE TO LOAD".
- **The Standalone's own audio-device file** is JUCE's, not ours: `%APPDATA%\TS Reborn\TS Reborn.settings` on Windows (Linux `~/.config/TS Reborn.settings`, macOS `~/Library/Application Support/TS Reborn.settings`), with the audio device, buffer size and MIDI inputs. JUCE also writes the wrapper's plugin state there on close (the sound, the controls and the disk and CD blocks the sampled sounds came from), and the Standalone restores it at start (A138; see "What a project keeps"). With 8 MB of sampled sounds loaded the file grows to about 15 MB. `TSR_SETTINGS_DIR` does not move it.
- **The VST3 does not write the shared memory file by itself.** A VST3 instance keeps its memory in the host's project (below) and never saves to the file on close or on a timer, so many instances cannot overwrite each other. A new instance starts from the file. **Copy to shared memory...** is the one way a VST3 writes it.

## Audio and MIDI

- **Standalone.** The settings page has JUCE's device selector: the audio driver (on Windows: Windows Audio, DirectSound and ASIO, A143, with the ASIO driver's control panel button), output device, buffer size, MIDI inputs and the MIDI output. The wrapper's own Options menu also stays. The Standalone's default layout has the Aux bus off, so Main and Aux play together on one stereo pair.
- **VST3 and AU.** The host owns the devices. MIDI comes from the host's track, every byte as the MIDI IN jack would receive it, sysex and real-time included (A108). The firmware itself takes Poly-Key and channel pressure from MIDI. A long sysex is held and enters at the MIDI wire's pace (31 250 baud, about 3 KB a second), so a 300 KB sequence dump takes about 100 s; the engine holds up to 512 KB (A101).
- **Outputs (A109).** Two stereo buses: Main and Aux. If the host turns Aux off, Aux is added into Main. When the host bypasses the plugin the machine keeps running and takes MIDI (so a note-off sent while bypassed is not lost), and the output is silent. The Aux outputs carry a track only when its Effects Bus Routing (Track Effects page) is `-AUX-`; the default routing sends everything to Main.
- **MIDI out (A133)** from the firmware goes to the host: the VST3's MIDI output and the Standalone's MIDI output device, as whole messages at the start of each block. Editors and librarians get the OS's replies. The OS receives sysex only with `SYS-EX=ON` (MIDI Control, third page); a new memory has it `OFF`. In the Standalone a sysex of 64 KB or more (a program BankSet) goes around JUCE's MIDI buffer, which cannot hold it: out to the MIDI output from a thread of its own, in from any enabled MIDI input (A145). A plugin's host cannot carry one.
- **Sending a .syx file (A136).** **Send SysEx File...** in the disk drive's menu (or a `.syx` dropped on the panel) sends the file into MIDI IN at the wire's pace, one message at a time with 100 ms after each, as a librarian would. Turn on `SYS-EX=ON` first (MIDI Control, third page). A 300 KB factory file takes about 90 s; the menu item shows how far it is and stops it.
- **DC (A134).** The outputs are AC-coupled, as the TS's analog board is: a 5 Hz one-pole high-pass on each output removes the few LSB of DC the chips' truncating arithmetic leaves after a note (OT12, T11).

## The VST3: the state in the project

The VST3 saves its state with the host's project, so a saved project brings each TS Reborn back as it was (A117). What is saved: the six parameters below, the sound to select again, the instance's whole 512 KB RAM (about 700 KB in the project) and the disk and CD blocks its sampled sounds were loaded from (see "What a project keeps" below). It is the running RAM once the machine has booted. Before the boot ends, it is the RAM the machine started from, so a project saved in the first seconds does not lose its memory.

When a project loads, the instance restarts from the project's RAM. Once the boot has ended, the app selects the saved sound and sets the analogs. A new instance, one not loaded from a project, starts from the shared memory file. The project also names the model the instance runs and keeps one RAM per model it has run (A137): switching the model keeps the RAM left, and switching back starts from it; a model not run yet starts from its own shared memory file. A project from before the TS-12 is a TS-10 project. Loading a project switches the instance to the project's model without changing the model new instances start as. The project keeps the sampled sounds' disk and CD blocks through a switch, but a switch back does not load them again: load them again yourself.

| | Standalone | VST3 |
|---|---|---|
| Start | from the memory file | from the project's RAM if the project has one, else from the memory file |
| Saves to the memory file on close and every 60 s | yes (A116) | **no** |
| "AUTO-LOAD ALL SAMPLED-SOUNDS" at power-on (memory that remembers a loaded sampled sound) | answered *YES* when the state JUCE saved on close holds the disks and CDs the sounds came from (A138); else asked, as on the TS (after **Power cycle...** too) | answered by the app during the boot: *YES* when the project holds the disks and CDs the sounds came from (A129, A130), else *NO* (A124); the question after loading a SAMPLE-BANKS file is still asked |
| Disk and CD blocks the OS read | kept in JUCE's wrapper state, saved on close (A138) | kept in the project (A129, "What a project keeps") |
| Sound and the controls | from JUCE's wrapper state (A138); the memory is still the file's | from the project |
| **Power cycle...** | a clean power-on: memory kept, sampled sounds not brought back (A138) | the same, for this instance |
| **Erase memory...** | zeros to the file, then a cold boot (Sound goes to 0) | this instance only; the file is left alone |
| **Copy to shared memory...** | not shown | asks first, then writes this instance's RAM to the shared file (once booted) |

**The six parameters** (A111): Volume, Data Entry, Pitch Wheel, Mod Wheel and CV Pedal (0 to 1, the position of the control as drawn) and Sound (a whole number, 0 to 127). A drag on a slider or wheel is one host gesture, so the host records automation. The pitch wheel springs back to centre. The Sound parameter follows the sound picked on the panel or by MIDI. With a Sound lane in read mode, the lane overrides panel picks, as automation does in any host.

**Data Entry never reaches raw 0** (A110). The slider's bottom is raw 1, because at raw 0 the OS rewrites the selected value and shows SYSTEM ERROR 144. A host lane at 0 is mapped the same way.

**What a project keeps** (A129). A VST3 instance also keeps, in its state, what the OS read from floppies and CDs
since the instance started or its project was last loaded: for each disk or CD volume, its kind (DD or HD floppy,
CD), its name as the OS asks for it, and the blocks read, with their bytes as first read. So a sampled sound loaded
from disk or CD comes back with the project even where the image files are not: when the project loads, the app
answers the power-on AUTO-LOAD question *YES*, puts stand-in media built from those blocks in the drives, and
answers each "INSERT DISK WITH NAME ..." prompt with the right one (A130, A131). This takes as long as the first
load did, up to about half a minute for a large CD sound; the display shows the OS loading. A disk or CD that is in
a drive when the project loads goes back in once that is done. A project saved meanwhile keeps the media it was
loaded with. Afterwards the project keeps only what this load read, so blocks of sounds no longer in memory, or of
files only browsed, drop out. If a sound could not be brought back (a prompt skipped, a read error), the project
keeps everything it was loaded with, so saving it again loses nothing (A129). There is no size limit: the project grows by about 1.35 times the bytes read (a
546-block CD sound, read as 143 CD sectors, adds about 400 KB). The Standalone keeps the same record in the state JUCE's wrapper saves on close and brings the sounds back the same way at its next start, from its memory file's RAM (A138).

**Which sounds come back** (A105). The app replays the last selection it saw (bank select and program change) once the boot has ended. The firmware always powers on to U0-0, so the display shows U0-0 for the boot and then changes. The rest of the memory (edited sounds, sequences, the system settings) is kept.

## Using the panel

- **Buttons.** A press is sent on mouse-down and its release on mouse-up, wherever the mouse is (A114). Space presses the focused button while held. Every control has a tooltip.
- **The chord latch** (A114). Right-click or Shift-click latches a button down, drawn pressed, until it is clicked again. That is how two buttons are held with one mouse. When the app stops being the foreground program (Alt-Tab), every button held by the mouse is released. Latched buttons stay down.
- **Sliders and wheels** drag vertically. The pitch wheel springs back to centre on mouse-up. The mod wheel stays where it is left.
- **Patch buttons.** The two buttons beside the wheels are the TS's patch selects (sent to the machine as the IEXP lines).
- **Keys.** Click near the front of a key for loud and near the back for soft (A115: strike 1 to 127 along the key, 1 to 120 on the TS-12, which the OS reads through its own TOUCH table). Dragging across the keys plays each key entered and releases the one left. Notes arriving on MIDI light their keys the same way.
- **Display.** Codes 0x20 to 0x7E are drawn as ASCII in the Ensoniq VFD font (tymcode, SIL OFL 1.1), the 14-segment characters of the instrument's display; others blank (A113, A141). Underlined cells get a bar under the character. Flashing cells and LEDs blink at 2 Hz. Right-click the display for **Show display codes**, a hex overlay of every cell.
- **The disk drive** (A119, A120). Click the drive on the panel for its menu: **Open Disk Image...**, **New Blank Disk (DD)**, **New Blank Disk (HD)**, **Save Disk Image**, **Save Disk Image As...**, **Eject** and a **Write Protected** tick. A disk image dropped on the panel opens too. The menu also has **Send SysEx File...** (A136, under Audio and MIDI). The slot shows the file's name, with "(modified)" once the OS has written to the disk since it was opened or saved; a new disk is "Untitled (blank)" until saved. Images: raw `.img` (819 200 bytes DD, 1 638 400 HD; the size decides the density, other sizes are refused), `.gkh`, Giebler `.ede`/`.eda`/`.edt`, and HxC `.hfe` (v1, MFM; T30). Giebler single files (`.eft`, T36, A146) open as a new HD disk holding the file; several chosen together (Open takes several) or dropped together make one disk. Such a disk has no file: the slot shows "<name>.EFT (new disk)", and Save Disk Image As... saves it as an image, never over the `.eft`. EPS and ASR instruments (`.efe`, `.efa`; T37) open the same way, up to 38 on a disk, as TYPE=SAMPLEDSND; they cannot share a disk with `.eft` files. EPS and ASR songs, banks, sequences and OS files are refused, since the TS does not load them, and so is an instrument over 1.6 MB. On the Disk Load page the OS lists only the TYPE shown: step TYPE to the file's type (1-SEQ/SONG, 60-SEQ/SONGS, 60-PRESETS ...). An `.hfe` may be a "super disk" of up to 255 cylinders, as an HxC or Gotek drive serves (a 5 MB HD disk with 255 cylinders loads a 3.9 MB sound into 8 MB of sample RAM); it saves as `.hfe` only, since `.img`, `.gkh` and Giebler files hold 80 cylinders. Opening puts the disk in without resetting the TS; the OS sees a disk change, as with a real drive.
  - **Save** writes the file the disk came from, in its format, through `<file>.tmp` and then a replace, so a failed save keeps the old file. A new disk or a read-only file can only be saved with **Save As...**, whose extension picks the format (`.img`, `.gkh`, `.ede`/`.eda`; anything else is raw). Saving takes a moment: the disk is copied between audio blocks and written by the 30 Hz timer, so **a save needs the audio running**. With no audio device open it is refused; if the audio stops while a save waits, the save finishes when the audio starts again. Open, New, Eject or closing the Standalone while a save waits: the first one waits for the save while the audio runs; otherwise, or for a second one, the prompt below asks, and Don't Save gives the save up (the old file is kept).
  - **Write Protected** (off at start) applies to the disk in the drive and to each disk put in: the OS then cannot write, as with the tab on a real disk.
  - Open, New, Eject, a dropped file and closing the Standalone ask first (Save, Don't Save, Cancel) when the disk has unsaved writes. The VST3 cannot ask when a project closes or the plugin is removed: unsaved writes are lost, and "(modified)" is the warning.
  - The drive starts empty: the disk is not remembered across a restart of the app, and the VST3's project state does not carry it (only the sounds loaded from it). A ROM-folder change or Erase keeps the disk in the drive.
- **The CD-ROM drive** (A127, A128). The emulated TS has the SP-4 SCSI board with a CD-ROM drive at SCSI ID 4 (the TS's own ID is 3). The panel has no CD drive, as the real TS-10 has only the rear connector: the disk drive's menu ends with the submenu **CD-ROM (SCSI ID 4)**, showing the CD's file name (greyed), **Insert CD Image...** and **Eject CD**. An `.iso` or `.cue` dropped on the panel goes in the CD drive.
  - Images: `.iso` (2048-byte sectors) and `.cue` with one `TRACK 01 MODE1/2352` from `INDEX 01 00:00:00` and its `.bin`. When the `.cue` names a path that does not exist (rippers write their own, such as `E:\...\DLM-CDR13.BIN`), the file of that name beside the `.cue` is used, in any case. Other layouts are refused with a message naming what is supported. The image is only read.
  - Sectors are read from the file as the OS asks for them, on a thread of the app's, so the image stays where it is and is never loaded whole. If the file goes away while in the drive (moved, deleted, a USB drive pulled out) the next read fails and the OS shows "DISK DRIVE NOT RESPONDING"; the TS keeps running.
  - To use it: Storage, then SCSI (Soft4), DEVICE-ID=4: STATUS shows the volume name once mounted (about 1.5 s after the page opens), and *LOAD* lists its directories (Musician's Manual Section 13, "SCSI Option").
  - Insert and eject need the audio running, as the floppy's. The CD stays in across a ROM-folder change or Erase, starts empty when the app starts, and is not in the VST3's project state.
- **Size.** The window opens at 1546 x 552 and resizes from 1030 x 368 up, keeping the panel's shape (A112).
- **Hiding the keyboard** (A139). The button beside the gear slides the lower strip (the keys, the wheels and the patch buttons) up under the top panel, and the window shrinks to the top panel: 1546 x 234 at the default width, for smaller screens. Click it again and the strip slides back down. In the Standalone the window's bottom follows the strip as it moves; in a DAW the window changes size once, after the strip has gone or before it comes back, since many hosts stutter on repeated resizes. A key, patch button or pitch-wheel drag still held is released first (the mod wheel keeps its value). The choice is remembered for the Standalone and every plugin window: the last one wins.

## Firmware behaviours to know

These are OS v3.10's own behaviour. The app does not work around them, except where stated.

- **The boot takes real time.** The play screen appears at about 3.5 s, on U0-0, and the OS plays notes from then on. At about 5.3 s (A104) the saved sound is restored (A105); that program change mutes the output and makes the OS ignore notes for about 50 ms (next item).
- **A sound change that loads a new effect mutes the output and makes the OS ignore notes for about 50 ms.** This shows after a program change, including the restore at the end of the boot. A note played within 50 ms of the change is lost. The app does not delay or resend notes.
- **Sample RAM is 8 MB** (A135), the TS-10's largest fitting (two 4M x 8 SIMMs): BankSets S8 and S9, 20 sampled-sound banks. BankSet + Bank 9 selects S9 in Sounds mode.
- **VOICE-MUTING** is a setting on the OS's System page. It is the firmware's own and the app passes it through unchanged. Its effect has not been checked here.
- **The OS sometimes answers a MIDI-in program change on MIDI out.** The cause is unknown (Low confidence). The app counts a program change that changes the sound and ignores the rest.

## Debug hooks

Environment variables read when the app starts. Neither is needed for normal use.

- **`TSR_SETTINGS_DIR=<folder>`** uses that folder instead of `%APPDATA%\TS Reborn` for `settings.xml` and the default memory file. The checks use it so they never touch your own settings and memory. It does not move the Standalone wrapper's `TS Reborn.settings`.
- **`TSR_SNAPSHOT_DIR=<folder>`** (checks only): `TSReborn_AppTests` writes PNGs of the painted editor there.

## Open items

- **SCSI** has a CD-ROM drive at ID 4 only; no SCSI hard disk. HFE v3 images are not read.
- **The TS-12** runs as a model (T31, A137). Not done: an on-screen control for channel pressure (the panel has none; MIDI channel pressure and `tsemu --analog PRESS=<raw>` reach it); other TS-12 OS versions than v3.10. What is left for a person is in `docs/verification-plan12.md`.
- **The OS's answer to a MIDI-in program change** (above) is unexplained.
- **The small print the photo has** (jack labels, "Bypass", "Replace w/FX") is not drawn.
- The person-only checks of Plans 4 and 5 were done by the user on 2026-11-15; what is left for a person is in `docs/verification-plan6.md`.
