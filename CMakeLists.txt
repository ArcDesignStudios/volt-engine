cmake_minimum_required(VERSION 3.16)
project(volt-engine LANGUAGES C CXX)

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

add_subdirectory(external/glm)
add_subdirectory(external/glfw)

add_subdirectory(external/bgfx)

add_library(volt-engine
    # Core
    src/core/window.cpp
)

# public headers are available to the engine and anything linking against it
target_include_directories(volt-engine
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(volt-engine
    PUBLIC
        glm::glm
        glfw
        bgfx
)
