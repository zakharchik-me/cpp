from conan import ConanFile
from conan.tools.cmake import cmake_layout

class ImgServer(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeToolchain", "CMakeDeps"

    def build_requirements(self):
        self.tool_requires("protobuf/3.21.12")

    def requirements(self):
        self.requires("boost/1.86.0")
        self.requires("protobuf/3.21.12")
        self.requires("opencv/4.10.0", options={"with_ffmpeg": False, "with_cuda": False})

    def layout(self):
        cmake_layout(self)
