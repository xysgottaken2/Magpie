"""Local source-pinned recipe for the upstream kuba-zip v0.3.2 release."""
from conan import ConanFile
from conan.tools.cmake import CMake, CMakeToolchain, cmake_layout
from conan.tools.files import copy, replace_in_file, rmdir
from pathlib import Path
import subprocess


class PinnedZip(ConanFile):
    name = "kuba-zip"
    version = "0.3.2"
    license = "Unlicense"
    homepage = "https://github.com/kuba--/zip"
    package_type = "library"
    settings = "os", "arch", "compiler", "build_type"
    options = {"shared": [True, False], "fPIC": [True, False]}
    default_options = {"shared": False, "fPIC": True}

    def config_options(self):
        if self.settings.os == "Windows":
            self.options.rm_safe("fPIC")

    def configure(self):
        if self.options.shared:
            self.options.rm_safe("fPIC")
        self.settings.rm_safe("compiler.cppstd")
        self.settings.rm_safe("compiler.libcxx")

    def layout(self):
        cmake_layout(self, src_folder="src")

    def source(self):
        # Fetch the exact commit advertised by the upstream release tag, not
        # the mutable/generated tarball whose digest failed verification.
        commit = "9a2b1d875be5d3822b85822fbcedde49473eba34"
        cwd = self.source_folder
        def git(*args):
            return subprocess.check_output(["git", *args], cwd=cwd, text=True).strip()
        git("init")
        git("fetch", "--depth=1", "https://github.com/kuba--/zip.git", commit)
        git("checkout", "--detach", "FETCH_HEAD")
        if git("rev-parse", "HEAD") != commit:
            raise RuntimeError("Unexpected kuba-zip source commit")
        git("fsck", "--strict", "--no-reflogs")

    def generate(self):
        tc = CMakeToolchain(self)
        tc.variables["CMAKE_DISABLE_TESTING"] = True
        tc.variables["ZIP_BUILD_DOCS"] = False
        tc.variables["ZIP_STATIC_PIC"] = self.options.get_safe("fPIC", True)
        tc.generate()

    def build(self):
        replace_in_file(self, str(Path(self.source_folder) / "CMakeLists.txt"), "-Werror", "")
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        copy(self, "UNLICENSE", self.source_folder, str(Path(self.package_folder) / "licenses"))
        CMake(self).install()
        rmdir(self, str(Path(self.package_folder) / "lib" / "cmake"))

    def package_info(self):
        self.cpp_info.libs = ["zip"]
        self.cpp_info.set_property("cmake_file_name", "zip")
        self.cpp_info.set_property("cmake_target_name", "zip::zip")
        if self.options.shared:
            self.cpp_info.defines.append("ZIP_SHARED")
