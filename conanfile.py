from conan import ConanFile
from conan.tools.cmake import cmake_layout

class LightingScene(ConanFile):
    name = "lab14_lighting_scene"
    version = "1.0"
    settings = "os", "compiler", "build_type", "arch"
    requires = ("glfw/3.4", "glad/0.1.36", "glm/1.0.1")
    generators = "CMakeDeps", "CMakeToolchain"
    def layout(self):
        cmake_layout(self)
