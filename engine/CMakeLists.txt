cmake_minimum_required(VERSION 3.20)
project(CosmosEngine VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ─────────────────────────────────────────────────────────────
#  Build type
# ─────────────────────────────────────────────────────────────
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# ─────────────────────────────────────────────────────────────
#  macOS / Apple Silicon settings
# ─────────────────────────────────────────────────────────────
if (APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64")   # M2 native
    set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0")
    # Suppress deprecation warnings for OpenGL on macOS
    add_definitions(-DGL_SILENCE_DEPRECATION)
endif()

# ─────────────────────────────────────────────────────────────
#  Compiler flags
# ─────────────────────────────────────────────────────────────
add_compile_options(
    -Wall -Wextra -Wpedantic
    -O3 -march=native
    -ffast-math
)

# ─────────────────────────────────────────────────────────────
#  Find packages
# ─────────────────────────────────────────────────────────────
find_package(OpenGL REQUIRED)

# GLFW — install via Homebrew:  brew install glfw
find_package(PkgConfig REQUIRED)
pkg_search_module(GLFW REQUIRED glfw3)

# ─────────────────────────────────────────────────────────────
#  Sources
# ─────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/core/Engine.cpp
    src/physics/Octree.cpp
    src/physics/PhysicsEngine.cpp
    src/rendering/Camera.cpp
    src/rendering/Renderer.cpp
    src/ai/AIEngine.cpp
    src/procedural/ProceduralGen.cpp
)

# ─────────────────────────────────────────────────────────────
#  Executable
# ─────────────────────────────────────────────────────────────
add_executable(CosmosEngine ${SOURCES})

target_include_directories(CosmosEngine PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${GLFW_INCLUDE_DIRS}
    ${OPENGL_INCLUDE_DIR}
)

target_link_libraries(CosmosEngine PRIVATE
    OpenGL::GL
    ${GLFW_LIBRARIES}
    "-framework Cocoa"
    "-framework IOKit"
    "-framework CoreFoundation"
)

# Link flags for GLFW
target_compile_options(CosmosEngine PRIVATE ${GLFW_CFLAGS_OTHER})

# ─────────────────────────────────────────────────────────────
#  Optional: link Metal/Accelerate for future GPU acceleration
# ─────────────────────────────────────────────────────────────
# target_link_libraries(CosmosEngine PRIVATE
#     "-framework Metal"
#     "-framework MetalKit"
#     "-framework Accelerate"
# )

# ─────────────────────────────────────────────────────────────
#  Install
# ─────────────────────────────────────────────────────────────
install(TARGETS CosmosEngine DESTINATION bin)
