"""Recipe for Conan 2:   conan create . --build=missing      (add -o "&:shared=True" for the shared library)

The package has the library cleed_core and the programs, without mkiv, which needs libtiff. See doc/library.rst.
"""
import os

from conan import ConanFile
from conan.tools.cmake import CMake, CMakeToolchain, cmake_layout
from conan.tools.files import copy, load, rmdir


class Cleed(ConanFile):
    name = "cleed"
    description = "Surface structures from low-energy electron diffraction (LEED), and the R factor as a library"
    license = "GPL-3.0-or-later"
    homepage = "https://github.com/Liam-Deacon/CLEED"
    package_type = "library"
    settings = "os", "arch", "compiler", "build_type"
    options = {"shared": [True, False], "fPIC": [True, False]}
    default_options = {"shared": False, "fPIC": True}
    implements = ["auto_shared_fpic"]
    exports_sources = ("CMakeLists.txt", "CMakeModules/*", "cmake_uninstall.cmake.in", "VERSION", "REVISION", "Readme.md",
                       "COPYING", "LICENSE.txt", "AUTHORS.txt", "data/phase/ORIGINS.txt", "src/*", "!src/contrib/*")

    def set_version(self):
        self.version = load(self, os.path.join(self.recipe_folder, "VERSION")).strip()

    def configure(self):            # everything in the package is C, cleed_core.hpp is only a header
        self.settings.rm_safe("compiler.libcxx")
        self.settings.rm_safe("compiler.cppstd")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        toolchain = CMakeToolchain(self)
        toolchain.blocks.remove("shared")       # it is only for cleed_core, the programs contain their libraries
        toolchain.cache_variables.update({
            "BUILD_SHARED_LIBS": False, "CLEED_CORE_SHARED": bool(self.options.shared),
            "CLEED_CORE_STATIC": not self.options.shared, "BUILD_MKIV": False, "BUILD_TESTING": False,
            "INSTALL_DOC": False, "USE_OPENMP": False, "WITH_PHASESHIFTS": False, "WITH_QT": False})
        toolchain.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        for component in ("runtime", "development"):
            CMake(self).install(component=component)
        for name in ("COPYING", "LICENSE.txt", "AUTHORS.txt", "src/leed_nsym/MPIR.txt"):   # MPIR: only for Windows
            copy(self, name, self.source_folder, os.path.join(self.package_folder, "licenses"))
        # Conan writes these files for each project
        rmdir(self, os.path.join(self.package_folder, "lib", "cmake"))
        rmdir(self, os.path.join(self.package_folder, "lib", "pkgconfig"))

    def package_info(self):
        static = not self.options.shared
        self.cpp_info.libs = ["cleed_coreStatic" if static and self.settings.os == "Windows" else "cleed_core"]
        if static and self.settings.os in ("Linux", "FreeBSD"):
            self.cpp_info.system_libs = ["m"]
        self.cpp_info.set_property("cmake_file_name", "cleed")
        self.cpp_info.set_property("cmake_target_name", "cleed::cleed_core")
        self.cpp_info.set_property("pkg_config_name", "cleed_core")
