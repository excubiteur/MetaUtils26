#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD_TYPE="${1:-Debug}"
PROFILE="$ROOT/conan/profiles/gcc16"
CONAN_BUILD="$ROOT/../conan/MetaUtils26"

# Install dependencies and generate toolchain
conan install "$ROOT" \
    --output-folder="$CONAN_BUILD" \
    --build=missing \
    -pr "$PROFILE" \
    -s build_type="$BUILD_TYPE" \
    -c tools.cmake.cmaketoolchain:generator=Ninja \
    -c tools.build:skip_test=True

