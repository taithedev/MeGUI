#!/bin/sh
# Builds the native library for this Linux or macOS machine and puts it where the jar picks it up.
set -e
cd "$(dirname "$0")/.."
case "$(uname -s)" in Darwin) os=osx ext=dylib ;; *) os=linux ext=so ;; esac
case "$(uname -m)" in arm64|aarch64) arch=arm64 ;; *) arch=x64 ;; esac
cmake -S native -B build/native -DCMAKE_BUILD_TYPE=Release -DMEGUI_SHARED=ON -DMEGUI_OUTPUT_NAME=megui_native
cmake --build build/native --parallel
out="src/main/resources/megui/native/$os-$arch"
mkdir -p "$out"
cp -L "build/native/libmegui_native.$ext" "$out/"
echo "Built $out/libmegui_native.$ext"
