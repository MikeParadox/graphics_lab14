cmake_minimum_required(VERSION 3.20)
project(Lab14_Lighting LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(glfw3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
add_executable(Lab14_Lighting src/main.cpp)
target_link_libraries(Lab14_Lighting PRIVATE glfw glad::glad glm::glm OpenGL::GL)
target_include_directories(Lab14_Lighting PRIVATE src)
target_compile_definitions(Lab14_Lighting PRIVATE
    ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
    SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src"
)
