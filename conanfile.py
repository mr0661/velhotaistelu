from conan import ConanFile


class ConvolutionConanFile(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeToolchain", "CMakeDeps"

    def requirements(self):
        self.requires("glm/0.9.9.8")
        self.requires("gtest/1.15.0")
        self.requires("nlohmann_json/3.11.3")
        if self.settings.os == "Windows":
            self.requires("glfw/3.4")
    def build_requirements(self):
        self.tool_requires("cmake/[>3.18]")
