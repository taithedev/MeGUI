"""Compiles the native library during installation when the package has none for this computer."""
import runpy
from pathlib import Path

from setuptools import Distribution, setup
from setuptools.command.build_py import build_py

root = Path(__file__).resolve().parent
tools = runpy.run_path(str(root / "tools" / "build_native.py"))
library = tools["library"]


class Build(build_py):
    def run(self):
        if not (root / "megui" / "lib" / library.target() / library.file_name()).exists():
            tools["build"]()
            self.__dict__.pop("data_files", None)  # look for the files again
        super().run()


class Native(Distribution):
    def has_ext_modules(self):
        return True


setup(cmdclass={"build_py": Build}, distclass=Native)
