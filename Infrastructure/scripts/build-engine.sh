#!/usr/bin/env bash
# Builds the C++ engine and installs it to Engine/builds/<version>, where the QA agent finds it.
#
#   ./Infrastructure/scripts/build-engine.sh             version 1.0.0, Release
#   ./Infrastructure/scripts/build-engine.sh 1.1.0 Debug
#
# Ubuntu needs: sudo apt install cmake g++ xorg-dev libgl1-mesa-dev

set -euo pipefail
version=${1:-1.0.0}
configuration=${2:-Release}
engine="$(cd "$(dirname "$0")/../../Engine" && pwd)"

if [[ ! $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "The version must look like 1.2.3, got '$version'." >&2
    exit 1
fi

cmake -S "$engine" -B "$engine/build" -DCMAKE_BUILD_TYPE="$configuration" -DRENDERCORE_VERSION="$version"
cmake --build "$engine/build" --parallel "$(nproc)"
cmake --install "$engine/build" --prefix "$engine/builds/$version"

echo "RenderCore $version is ready in Engine/builds/$version"
