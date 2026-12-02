# Plan 19 verification: ASIO and the Audio Unit

2026-12-02, branch `plan19-asio-and-au`. Decisions A143 and A144, taken from the masonasons fork
(<https://github.com/masonasons/ensoniq-ts-reborn>, its A140 and A134, by Bryn). The user chose these two of the
fork's features. Only the app and the release scripts changed. `src/` is untouched, so no reference hash moved.

## What changed

- **ASIO (A143).** `app/CMakeLists.txt` compiles JUCE's ASIO device into the Windows Standalone when the ASIO SDK
  is at `TSR_ASIO_SDK_DIR` or can be downloaded. `tools\dist.ps1` requires it.
- **AU (A144).** The Mac build adds the AU format. `tools/dist.sh` builds a macOS release folder with the ROMs in
  each bundle. A125's ROM search finds a `roms` folder beside a package (beside `TS Reborn.app`). The settings
  page now marks a package's ROMs `(inside the package)`, not `(inside the VST3 package)`.

Departures from the fork:

- The Mac build is not limited to Apple Silicon. The fork's reason was Prism, which this project does not use.
- The SDK is downloaded with `file(DOWNLOAD)`, not FetchContent, so a failed download leaves ASIO off with a warning
  instead of stopping the configure.

## Checks run here

- **The ASIO configure paths**, each in a fresh build folder:
  - Visual Studio's CMake 3.31.6 downloaded the SDK, the hash matched, and the log said `ASIO enabled`.
  - The MinGW CMake 3.31 failed the download (status 60: GnuTLS cannot check the certificate). It went on with
    `ASIO off`.
  - The same MinGW configure with `-DTSR_REQUIRE_ASIO=ON` stopped.
- **The MSVC x64 app build and the app checks:** see the table below.
- **`rom_folder_order`** has a new case: a `.app` with `roms` beside it (taken, stored), then its own
  `Contents/Resources/roms` (taken first, not stored).

| | Result |
|---|---|
| MSVC x64 app build (Standalone, VST3, app checks), ASIO on | Built, no warnings; `JUCE_ASIO=1`, and the program holds JUCE's ASIO device |
| `TSReborn_AppTests` | all passed (with the ROMs and `ENS_DISK_DIR`; `TSR_RELEASE_VST3` not set) |

## User to run

- **ASIO:** on Windows, the Standalone's settings page lists ASIO among the audio drivers. With an ASIO driver
  selected the TS plays, and the driver's control panel button opens its window.
- **On a Mac**, which is not available here:
  1. `cmake --build build-mac-app --target TSReborn_Standalone TSReborn_VST3 TSReborn_AU` builds.
  2. `auval -v aumu Tsrb Tsre` passes.
  3. Logic or GarageBand loads the AU and plays it, and a project reopens with its sound.
  4. `tools/dist.sh` writes `dist/TS Reborn-1.1.0-macos`, and each bundle there starts on its own ROMs.

## Left open

The fork's other features (host controls, presets, speech and the key map, Windows 7, the CI release workflow)
were not taken. See the comparison in this plan's session.
