#!/usr/bin/env bash
set -euo pipefail

# Resolve paths relative to this script, so it works from any working directory.
REPO_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
SOURCE_TEST_DIR="$REPO_DIR/test_package"
EXTERNAL_TEST_DIR="$REPO_DIR/../conan-tests/MetaUtils26"

# Sync test_package to a location outside the repository.
mkdir -p "$EXTERNAL_TEST_DIR"
if command -v rsync >/dev/null 2>&1; then
    rsync -a --delete "$SOURCE_TEST_DIR/" "$EXTERNAL_TEST_DIR/"
else
    find "$EXTERNAL_TEST_DIR" -mindepth 1 -maxdepth 1 -exec rm -rf -- {} +
    cp -a "$SOURCE_TEST_DIR/." "$EXTERNAL_TEST_DIR/"
fi

cd "$REPO_DIR"

conan create . \
    -pr conan/profiles/gcc16 \
    --build=missing \
    --test-folder="$EXTERNAL_TEST_DIR"
