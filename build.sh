#!/usr/bin/env bash
set -euo pipefail

echo "Building bootstrap..."

g++ $(< compile_flags.txt) \
    platform/platform_linux.cpp \
    core/filesystem/path.cpp \
    lambda/lambda.cpp \
    api/main.cpp \
    -o bootstrap

if command -v strip &>/dev/null; then
    strip -s bootstrap
    echo "Stripped binary successfully!"
fi

echo "Build complete! Output binary: bootstrap (Size: $(du -sh bootstrap | cut -f1))"
