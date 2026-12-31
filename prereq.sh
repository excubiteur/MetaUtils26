#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"

BUILD_TYPE="${1:-Debug}"

CONAN_BUILD="$ROOT/../conan/MetaUtils26"

# Install dependencies and generate toolchain
conan install "$ROOT" \
    --output-folder="$CONAN_BUILD" \
    --build=missing \
    -s build_type="$BUILD_TYPE"

