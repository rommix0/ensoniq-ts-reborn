#!/usr/bin/env bash
# Linux and macOS counterpart of tools/dist.ps1. DECISION A126, A144.
# DECISION A149: never the ROMs, which are Ensoniq's: the user supplies them.
#
# Linux: builds the TS Reborn Standalone and VST3 (GCC x64, Release, static libstdc++ and libgcc) in
# build-dist-linux and assembles "dist/TS Reborn-<version>-linux": TS Reborn, the TS Reborn.vst3 package, README.md
# with panel.png, LICENSE, CHANGELOG.md, the display font's OFL-EnsoniqVFD.txt (A141) and the app guide.
#
# macOS: builds the Standalone, VST3 and AU (Apple clang, Release, for this Mac's CPU) in build-dist-mac and
# assembles "dist/TS Reborn-<version>-macos": TS Reborn.app, TS Reborn.vst3 and TS Reborn.component, each with the
# font's license inside (Contents/Resources), and the same documents. Each bundle is signed again
# ad hoc after the file goes in (an arm64 Mac does not load a bundle whose signature no longer matches); there is no
# Developer ID signature or notarization, so a downloaded copy needs its quarantine removed (docs/tsapp.md).
#
#   tools/dist.sh [--juce-source <JUCE checkout>]
#
# Without --juce-source the first configure downloads
# JUCE (app/CMakeLists.txt) into the build folder's _deps.
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD

juce_source=
while [ $# -gt 0 ]; do
    case $1 in
        --juce-source) juce_source=${2:?--juce-source needs a folder}; shift 2 ;;
        *) echo "unknown argument: $1" >&2; exit 1 ;;
    esac
done

version=$(sed -nE 's/^ *VERSION ([0-9]+\.[0-9]+\.[0-9]+).*/\1/p' app/CMakeLists.txt | head -1)
[ -n "$version" ] || { echo 'No VERSION in app/CMakeLists.txt' >&2; exit 1; }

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
fi
# DECISION A149: stop if a ROM got in, for instance through a package in the build folder.
found=$(find "$out" -type f -name '*.bin')
[ -z "$found" ] || { echo "ROM in the release folder: $found" >&2; exit 1; }
echo "dist: $root/$out"
