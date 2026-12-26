# Building TS Reborn, step by step

This guide starts from nothing and ends with `TS Reborn.exe` and the `TS Reborn.vst3` plugin in a folder you can
use. No programming is needed: you install two free tools, download the code, run one command, and add
your ROM files. Windows is first; Linux and macOS are at the end.

**You need your own ROM files.** They are Ensoniq's copyrighted firmware and samples, so they are not part of the
download or of what the build makes. They are listed in [the README](../README.md#the-roms); the build itself does not
need them.

## Windows

### 1. Install Visual Studio with C++

1. Download **Visual Studio Community** (free) from <https://visualstudio.microsoft.com/downloads/>. Visual
   Studio 2022 is tested. A newer one should also work.
2. Run the installer. On the **Workloads** tab, tick **Desktop development with C++**. Leave the parts it
   selects by itself as they are (they include "C++ CMake tools for Windows", which this needs).
3. Click **Install** and wait for it to finish (several GB). Restart if it asks.

If you already have Visual Studio, open **Visual Studio Installer** from the Start menu, click **Modify**, and
check that **Desktop development with C++** is ticked.

### 2. Install Git

Download **Git for Windows** from <https://git-scm.com/download/win> and install it. The default answer to every
question in the installer is fine. The build uses Git to download JUCE, the library the app's window and plugin
are made with.

### 3. Download the code

1. Open the Start menu, type **Developer PowerShell**, and open **Developer PowerShell for VS 2022** (or the one
   for your version). Use this window for every step below. A plain PowerShell window may not find CMake.
2. Make a short folder for it and download the code:

   ```powershell
   mkdir C:\src
   cd C:\src
   git clone https://github.com/rommix0/ensoniq-ts-reborn.git
   cd ensoniq-ts-reborn
   ```

   A short path like `C:\src` is the safest choice: some file paths in the build are long, and Windows limits
   how long a path can be.

### 4. Build

Still in the same window, in the `ensoniq-ts-reborn` folder, run:

```powershell
powershell -ExecutionPolicy Bypass -File tools\dist.ps1
```

- The first run downloads JUCE (about 150 MB) and Steinberg's ASIO SDK (a few MB, for ASIO drivers in the
  Standalone) and then compiles. It takes a few minutes (up to about 15 on a
  slow PC), and prints a lot of text. Warnings in that text are normal.
- It is finished when the last line reads `dist: C:\src\ensoniq-ts-reborn\dist\TS Reborn-1.3.0`.

### 5. Add your ROMs and run it

Open `C:\src\ensoniq-ts-reborn\dist\TS Reborn-1.3.0` in Explorer. Make a folder named `roms` in it, beside
`TS Reborn.exe`, and in that the folders `os` and `waves`. Copy your four `ts10_310` and `ts12_310` files into `roms\os`,
and the four `9014...` and `9013...` files into `roms\waves`, with the exact file names in
[the README's table](../README.md#the-roms). (Or keep them in a folder of your own and pick it on the settings page,
**Choose folder...**. Building again replaces a release folder of the same version, a `roms` folder in it included.)

- **The Standalone app:** double-click `TS Reborn.exe`. On the settings page (the gear on the panel) pick your
  audio output and your MIDI keyboard. ASIO drivers are listed too.
- **The VST3 plugin:** copy the whole `TS Reborn.vst3` folder into `C:\Program Files\Common Files\VST3`, then
  rescan plugins in your DAW. It uses the ROM folder the Standalone found, so start that once first, or choose the
  folder on the plugin's own settings page.

The whole `TS Reborn-1.3.0` folder can be moved anywhere. The program finds the ROMs in its `roms` folder; start it once
after a move, so the plugin finds them again too.

### Getting a newer version later

In Developer PowerShell:

```powershell
cd C:\src\ensoniq-ts-reborn
git pull
powershell -ExecutionPolicy Bypass -File tools\dist.ps1
```

Later builds are faster: JUCE is already downloaded and only changed files are compiled.

### If something goes wrong

| What you see | What to do |
|---|---|
| `cmake : The term 'cmake' is not recognized` | You are in a plain PowerShell window. Open **Developer PowerShell for VS** (step 3). If that also fails, add "C++ CMake tools for Windows" in the Visual Studio Installer. |
| `No Visual Studio with C++ found` | The C++ workload is missing. Add **Desktop development with C++** (step 1). |
| `git` is not recognized, or the configure stops with an error naming git | Install Git (step 2), then close and reopen Developer PowerShell. |
| `running scripts is disabled on this system` | Type the whole command from step 4, including `powershell -ExecutionPolicy Bypass -File`. |
| `No ROM folder` or `ROM MISSING: ...` on the panel's display | The ROMs, or the named file, are not in the `roms` folder. Add your own copy, with that exact name and folder (step 5). |
| A build that worked before fails after `git pull` | Delete the `build-dist` folder inside `ensoniq-ts-reborn` and run step 4 again. |
| `ASIO is required ... the ASIO SDK is not available` | The ASIO SDK download from steinberg.net failed. Check the internet connection and run step 4 again. If the line above it says `SSL peer certificate`, the `cmake` found first is not Visual Studio's (MinGW's, for one, cannot check the certificate): run step 4 in **Developer PowerShell for VS**. |
| `Filename too long`, or other errors about long paths | Move the folder to a short path such as `C:\src` (step 3), or delete `build-dist` and build again from there. |

### Why "Open Folder" in Visual Studio is not enough

Visual Studio can open the `ensoniq-ts-reborn` folder and build it, but that builds only the emulator core and
its tests (`ens_tests.exe`, `tsemu.exe`), not the app. The app needs the CMake option `ENS_BUILD_APP=ON`, which
`tools\dist.ps1` sets for you. The commands for developers are in [tsapp.md](tsapp.md#building) and
[AGENTS.md](../AGENTS.md#building).

## Linux (Ubuntu 24.04 or similar)

```bash
sudo apt install build-essential cmake ninja-build git pkg-config libasound2-dev libfreetype-dev \
  libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev \
  libxrender-dev libgl1-mesa-dev
git clone https://github.com/rommix0/ensoniq-ts-reborn.git
cd ensoniq-ts-reborn
tools/dist.sh
```

The result is `dist/TS Reborn-1.3.0-linux`. Put your ROM files in `roms/os` and `roms/waves` beside `TS Reborn`
([names and folders](../README.md#the-roms)). Run `TS Reborn` there, or copy `TS Reborn.vst3` to `~/.vst3`.

## macOS

Install Xcode's command-line tools (`xcode-select --install` in Terminal) and CMake (from <https://cmake.org> or
`brew install cmake`). Then:

```bash
git clone https://github.com/rommix0/ensoniq-ts-reborn.git
cd ensoniq-ts-reborn
cmake -S . -B build-mac-app -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DENS_BUILD_APP=ON
cmake --build build-mac-app --target TSReborn_Standalone TSReborn_VST3 TSReborn_AU
```

The app is `build-mac-app/app/TSReborn_artefacts/Release/Standalone/TS Reborn.app`. On its first start, click the gear on the
panel, then **Choose folder...**, and pick the folder with your own ROM files, in its `os` and `waves` subfolders
([names and folders](../README.md#the-roms)), or put it beside `TS Reborn.app`, named `roms`. The plugins are `.../VST3/TS Reborn.vst3` and `.../AU/TS Reborn.component` (for Logic and GarageBand):
copy them to `~/Library/Audio/Plug-Ins/VST3` and `~/Library/Audio/Plug-Ins/Components`.

`tools/dist.sh` on a Mac builds all three and writes `dist/TS Reborn-1.3.0-macos`, without
ROMs: add them the same way.
