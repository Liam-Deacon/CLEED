"""Builds a program with the package, and runs it and one program of the package."""
import os

from conan import ConanFile
from conan.tools.build import can_run
from conan.tools.cmake import CMake, cmake_layout


class TestPackage(ConanFile):
    settings = "os", "arch", "compiler", "build_type"
    generators = "CMakeDeps", "CMakeToolchain"

    def requirements(self):
        self.requires(self.tested_reference_str, run=True)        # run: the programs are in the path

    def layout(self):
        cmake_layout(self)

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def test(self):
        if can_run(self):
            program = os.path.join(self.build_folder, self.cpp.build.bindir, "compare")
            data = os.path.join(self.source_folder, "..", "examples", "models", "nicu")
            self.run(f'"{program}" nicu_11.smo2 nicu_11.fsm', cwd=data, env="conanrun")
            self.run("cleed_nsym --version", env="conanrun")
