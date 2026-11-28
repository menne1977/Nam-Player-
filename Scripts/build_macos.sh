#!/bin/bash
# NAM Player - lokaler macOS-Build (Universal: Apple Silicon + Intel)
# Voraussetzungen: Xcode (oder Command Line Tools: xcode-select --install), CMake (brew install cmake)
set -e
cd "$(dirname "$0")/.."
cmake -S . -B build-mac -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DDTM_BUILD_STANDALONE=ON
cmake --build build-mac --config Release --target NamPlayer_VST3 NamPlayer_Standalone -- -quiet
echo
echo "Fertig:"
echo "  VST3:       build-mac/NamPlayer_artefacts/Release/VST3/NAM Player.vst3"
echo "  Standalone: build-mac/NamPlayer_artefacts/Release/Standalone/NAM Player.app"
echo "Installieren: Scripts/install_macos.sh"
