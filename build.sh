#!/usr/bin/env bash
set -euo pipefail

echo "Building bootstrap..."

# Find all .cpp files under the directory and sort them for deterministic builds
mapfile -t cpp_files < <(find . -type f -name "*.cpp" | sort)

clang++ -fuse-ld=lld $(< compile_flags.txt) \
    "${cpp_files[@]}" \
    -o bootstrap

# Prefer llvm-strip (multi-architecture support), fall back to standard strip with error tolerance
if command -v llvm-strip &>/dev/null; then
    llvm-strip -s bootstrap
    echo "Stripped binary successfully using llvm-strip!"
elif command -v strip &>/dev/null; then
    if strip -s bootstrap &>/dev/null; then
        echo "Stripped binary successfully using strip!"
    else
        echo "Warning: Standard strip failed to process the binary (likely due to target architecture mismatch)."
    fi
fi

echo "Build complete! Output binary: bootstrap (Size: $(du -sh bootstrap | cut -f1))"
