cmake_minimum_required(VERSION 3.25)
project(volt-engine LANGUAGES C CXX)

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

# Enable build tools so shaderc target exists
set(BGFX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BGFX_BUILD_TOOLS ON CACHE BOOL "" FORCE)
set(BGFX_INSTALL OFF CACHE BOOL "" FORCE)

# Exclude third-party dependencies from compile_commands.json so clangd only borrows your engine flags
set(CMAKE_EXPORT_COMPILE_COMMANDS OFF)
add_subdirectory(external/glm SYSTEM)
add_subdirectory(external/glfw SYSTEM)
add_subdirectory(external/bgfx SYSTEM)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Expose shaderc executable generator expression to parent scope (rails)
set(VOLT_SHADERC_EXECUTABLE $<TARGET_FILE:shaderc> PARENT_SCOPE)

add_library(volt-engine
    
    # Core

    src/core/window.cpp
    src/core/input.cpp

    # Graphics

    src/graphics/renderer.cpp
    src/graphics/command_buffer.cpp
    src/graphics/texture.cpp
    src/graphics/font.cpp
    src/graphics/text.cpp
    src/graphics/glb_loader.cpp

    # UI

    src/ui/ui_renderer.cpp
)

target_compile_features(volt-engine PUBLIC cxx_std_20)

target_compile_definitions(volt-engine PUBLIC
    VOLT_SHADER_PATH="${VOLT_SHADER_PATH}"
    VOLT_FONT_PATH="${VOLT_FONT_PATH}"
)

target_include_directories(volt-engine
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/external/stb
        ${CMAKE_CURRENT_SOURCE_DIR}/external/cgltf
)

# Target linking propagates include paths cleanly without hardcoded external/... folders
target_link_libraries(volt-engine
    PUBLIC
        glm::glm
        bgfx
        bx
        bimg
        glfw
)
