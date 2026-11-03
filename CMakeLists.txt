cmake_minimum_required(VERSION 3.16)
project(volt-engine LANGUAGES C CXX)

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

# Enable build tools so shaderc target exists
set(BGFX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BGFX_BUILD_TOOLS ON CACHE BOOL "" FORCE)
set(BGFX_INSTALL OFF CACHE BOOL "" FORCE)

add_subdirectory(external/glm)
add_subdirectory(external/glfw)
add_subdirectory(external/bgfx)

# Expose shaderc executable generator expression to parent scope (rails)
set(VOLT_SHADERC_EXECUTABLE $<TARGET_FILE:shaderc> PARENT_SCOPE)

add_library(volt-engine
    # Core
    src/core/window.cpp
    src/core/input.cpp

    # Graphics
    src/graphics/renderer.cpp
    src/graphics/command_buffer.cpp
)

target_compile_definitions(volt-engine PUBLIC
    VOLT_SHADER_PATH="${VOLT_SHADER_PATH}"
)

target_include_directories(volt-engine
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include/
        ${CMAKE_CURRENT_SOURCE_DIR}/external/glm/glm
        ${CMAKE_CURRENT_SOURCE_DIR}/external/bgfx/bgfx/include
        ${CMAKE_CURRENT_SOURCE_DIR}/external/bgfx/bx/include
        ${CMAKE_CURRENT_SOURCE_DIR}/external/bgfx/bimg/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(volt-engine
    PUBLIC
        glm::glm
        glfw
        bgfx
)
