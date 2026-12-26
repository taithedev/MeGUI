"""Builds the native library for this computer and puts it inside the package. Needs CMake and a C++ compiler."""
import importlib.util
import shutil
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("_library", root / "megui" / "_library.py")
library = importlib.util.module_from_spec(spec)
spec.loader.exec_module(library)


def build() -> Path:
    folder = root / "build" / "native"
    subprocess.run(["cmake", "-S", root / "native", "-B", folder, "-DCMAKE_BUILD_TYPE=Release", "-DMEGUI_SHARED=ON", "-DMEGUI_OUTPUT_NAME=megui_native"], check=True)
    subprocess.run(["cmake", "--build", folder, "--config", "Release", "--parallel"], check=True)
    built = next(p for p in (folder / library.file_name(), folder / "Release" / library.file_name()) if p.exists())
    out = root / "megui" / "lib" / library.target()
    out.mkdir(parents=True, exist_ok=True)
    return Path(shutil.copy(built.resolve(), out / library.file_name()))


if __name__ == "__main__":
    print("Built", build())
