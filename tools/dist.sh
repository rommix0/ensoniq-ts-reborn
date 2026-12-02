#!/usr/bin/env bash
# Linux and macOS counterpart of tools/dist.ps1. DECISION A126, A144. The ROMs are Ensoniq's.
#
# Linux: builds the TS Reborn Standalone and VST3 (GCC x64, Release, static libstdc++ and libgcc) in
# build-dist-linux and assembles "dist/TS Reborn-<version>-linux": TS Reborn, the TS Reborn.vst3 package, README.md
# with panel.png, LICENSE, CHANGELOG.md, the display font's OFL-EnsoniqVFD.txt (A141), the app guide, and the eight
# ROM files (the app loads six of them per model), in roms/ beside the program and again inside the VST3 package
# (Contents/Resources/roms).
#
# macOS: builds the Standalone, VST3 and AU (Apple clang, Release, for this Mac's CPU) in build-dist-mac and
# assembles "dist/TS Reborn-<version>-macos": TS Reborn.app, TS Reborn.vst3 and TS Reborn.component, each with the
# eight ROMs and the font's license inside (Contents/Resources), and the same documents. Each bundle is signed again
# ad hoc after the files go in (an arm64 Mac does not load a bundle whose signature no longer matches); there is no
# Developer ID signature or notarization, so a downloaded copy needs its quarantine removed (docs/tsapp.md).
#
#   tools/dist.sh [--rom-folder <folder>] [--juce-source <JUCE checkout>]
#
# --rom-folder defaults to the repository's roms folder. Without --juce-source the first configure downloads
# JUCE (app/CMakeLists.txt) into the build folder's _deps.
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD

rom_folder=$root/roms
juce_source=
while [ $# -gt 0 ]; do
    case $1 in
        --rom-folder) rom_folder=${2:?--rom-folder needs a folder}; shift 2 ;;
        --juce-source) juce_source=${2:?--juce-source needs a folder}; shift 2 ;;
        *) echo "unknown argument: $1" >&2; exit 1 ;;
    esac
done

version=$(sed -nE 's/^ *VERSION ([0-9]+\.[0-9]+\.[0-9]+).*/\1/p' app/CMakeLists.txt | head -1)
[ -n "$version" ] || { echo 'No VERSION in app/CMakeLists.txt' >&2; exit 1; }

# The eight files (the six RomFolder.cpp loads, plus the TS-12 OS pair), with their sizes: checked before anything is built or written.
roms=(os/ts10_310h.bin:262144 os/ts10_310l.bin:524288
      os/ts12_310h.bin:262144 os/ts12_310l.bin:524288
      waves/901401_u41.bin:2097152 waves/901301_u43.bin:1048576
      waves/901402_u45.bin:2097152 waves/901302_u46.bin:1048576)
for entry in "${roms[@]}"; do
    f=${entry%%:*} want=${entry##*:}
    [ -f "$rom_folder/$f" ] || { echo "ROM missing: $f in $rom_folder" >&2; exit 1; }
    size=$(wc -c < "$rom_folder/$f" | tr -d ' ')  # BSD stat (macOS) has no -c
    [ "$size" = "$want" ] || { echo "ROM $f is $size bytes, not $want" >&2; exit 1; }
done

copy_roms() {  # copy_roms <folder>
    for entry in "${roms[@]}"; do
        f=${entry%%:*}
        mkdir -p "$(dirname "$1/$f")"
        cp "$rom_folder/$f" "$1/$f"
    done
}

if [ "$(uname -s)" = Darwin ]; then
    build=build-dist-mac
    if [ ! -f $build/CMakeCache.txt ]; then
        cfg=(-S . -B $build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DENS_BUILD_APP=ON)
        if [ -n "$juce_source" ]; then cfg+=("-DFETCHCONTENT_SOURCE_DIR_JUCE=$juce_source"); fi
        cmake "${cfg[@]}"
    fi
    cmake --build $build --config Release --target TSReborn_Standalone TSReborn_VST3 TSReborn_AU

    art=$build/app/TSReborn_artefacts/Release
    out="dist/TS Reborn-$version-macos"
    rm -rf "$out"
    mkdir -p "$out"
    cp -R "$art/Standalone/TS Reborn.app" "$art/VST3/TS Reborn.vst3" "$art/AU/TS Reborn.component" "$out/"
    cp README.md panel.png LICENSE CHANGELOG.md "$out/"
    cp app/resources/fonts/OFL.txt "$out/OFL-EnsoniqVFD.txt"
    cp docs/tsapp.md "$out/APP-GUIDE.md"
    for bundle in "TS Reborn.app" "TS Reborn.vst3" "TS Reborn.component"; do
        copy_roms "$out/$bundle/Contents/Resources/roms"
        cp app/resources/fonts/OFL.txt "$out/$bundle/Contents/Resources/OFL-EnsoniqVFD.txt"
        codesign --force --deep --sign - "$out/$bundle"
    done
else
    build=build-dist-linux
    if [ ! -f $build/CMakeCache.txt ]; then
        cfg=(-S . -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release -DENS_BUILD_APP=ON
             "-DCMAKE_EXE_LINKER_FLAGS=-static-libstdc++ -static-libgcc"     # runs without this GCC's libstdc++
             "-DCMAKE_MODULE_LINKER_FLAGS=-static-libstdc++ -static-libgcc")
        if [ -n "$juce_source" ]; then cfg+=("-DFETCHCONTENT_SOURCE_DIR_JUCE=$juce_source"); fi
        cmake "${cfg[@]}"
    fi
    cmake --build $build --target TSReborn_Standalone TSReborn_VST3

    art=$build/app/TSReborn_artefacts/Release
    out="dist/TS Reborn-$version-linux"
    rm -rf "$out"
    mkdir -p "$out"
    cp "$art/Standalone/TS Reborn" "$out/"
    cp -r "$art/VST3/TS Reborn.vst3" "$out/"
    cp README.md panel.png LICENSE CHANGELOG.md "$out/"
    # The display's font (A141) is inside both programs; its license goes with each, the VST3 being installed alone.
    cp app/resources/fonts/OFL.txt "$out/OFL-EnsoniqVFD.txt"
    cp app/resources/fonts/OFL.txt "$out/TS Reborn.vst3/Contents/Resources/OFL-EnsoniqVFD.txt"
    cp docs/tsapp.md "$out/APP-GUIDE.md"
    copy_roms "$out/roms"
    copy_roms "$out/TS Reborn.vst3/Contents/Resources/roms"
fi
echo "dist: $root/$out"
