"""Finds the native library for this computer."""
import os
import platform
import sys
from pathlib import Path


def target() -> str:
    system = {"win32": "win", "darwin": "osx"}.get(sys.platform, "linux")
    arch = {"amd64": "x64", "x86_64": "x64", "aarch64": "arm64"}.get(platform.machine().lower(), platform.machine().lower())
    # A 32-bit Python also reports a 64-bit processor.
    return f"{system}-{arch if sys.maxsize > 2**32 else 'x86'}"


def file_name() -> str:
    return {"win32": "megui_native.dll", "darwin": "libmegui_native.dylib"}.get(sys.platform, "libmegui_native.so")


def find() -> str:
    override = os.environ.get("MEGUI_LIBRARY")
    if override:
        return override
    path = Path(__file__).parent / "lib" / target() / file_name()
    if not path.exists():
        raise ImportError(f"MeGUI has no native library for {target()}. Install CMake and a C++ compiler, then run: python tools/build_native.py")
    return str(path)
