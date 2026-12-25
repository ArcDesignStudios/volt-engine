# Volt Engine

Volt is a C++20 graphics engine built on GLFW and bgfx. It provides window and input handling, resource management, deferred command rendering, a small ECS, retained-mode UI, mesh and texture loading, text rendering, and shader compilation tools.

> **Status:** stable v0.0.1. Volt is under active development and its API may change.

## Features

- Cross-platform window creation and input through GLFW
- bgfx-based rendering with scene and UI render passes
- Static and dynamic meshes, textures, pipelines, fonts, and shaders
- Command buffers with batched and instanced rendering
- Generation-safe entity-component-system handles
- Perspective and orthographic cameras
- Retained-mode UI elements with anchors, scaling, and batch rendering
- GLB/GLTF loading support
- CMake integration with shader compilation tooling

## Requirements

- C++20-capable compiler
- CMake 3.25 or newer
- A platform and graphics API supported by bgfx
- Git submodules initialized

Dependencies included as Git submodules:

- bgfx
- GLFW
- GLM
- stb
- cgltf

## Getting Started

Clone the repository with its submodules:

```bash
git clone --recurse-submodules https://github.com/ArcDesignStudios/volt-engine.git
cd volt-engine
```

For an existing clone, initialize submodules with:

```bash
git submodule update --init --recursive
```

Configure and build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

This builds the `volt-engine` CMake library target; it does not produce a standalone executable.

## Using Volt in a CMake Project

Add Volt as a subdirectory and link the engine target:

```cmake
cmake_minimum_required(VERSION 3.25)
project(MyVoltApp LANGUAGES CXX)

add_subdirectory(path/to/volt-engine)

add_executable(MyVoltApp src/main.cpp)
target_compile_features(MyVoltApp PRIVATE cxx_std_20)
target_link_libraries(MyVoltApp PRIVATE volt-engine)
```

Set asset paths during CMake configuration if needed:

```bash
cmake -S . -B build \
  -DVOLT_SHADER_PATH="${PWD}/assets/shaders" \
  -DVOLT_FONT_PATH="${PWD}/assets/fonts"
```

Include the umbrella header to access the public APIs:

```cpp
#include <volt/volt.hpp>
```

## Basic Application Loop

```cpp
#include <volt/volt.hpp>

int main()
{
    auto window = volt::core::Window::create({
        .width = 1280,
        .height = 720,
        .title = "Volt Application",
    });

    if (!window) {
        return 1;
    }

    volt::graphics::ResourceManager resources;

    volt::graphics::Camera camera({
        .fov = 60.0f,
        .aspect_ratio = 16.0f / 9.0f,
        .near_plane = 0.1f,
        .far_plane = 100.0f,
        .position = {0.0f, 0.0f, -3.0f},
        .target = {0.0f, 0.0f, 0.0f},
        .up_vec = {0.0f, 1.0f, 0.0f},
    });

    volt::graphics::RendererDescriptor rendererDesc;
    rendererDesc.window = window.get();
    rendererDesc.resourceManager = &resources;
    rendererDesc.mainCamera = &camera;
    rendererDesc.v_sync = true;

    auto renderer = volt::graphics::Renderer::create(rendererDesc);
    if (!renderer) {
        return 1;
    }

    while (!window->shouldClose()) {
        window->pollEvents();

        renderer->beginFrame();
        // Submit render commands and UI here.
        renderer->endFrame();
    }

    resources.shutdown();
    return 0;
}
```

## ECS

Create entities and attach typed components:

```cpp
volt::ecs::VoltECS ecs;

auto entity = ecs.createEntity();
ecs.addComponent<volt::ecs::TransformComponent>(
    entity,
    volt::ecs::TransformComponent{
        .position = {0.0, 0.0, 0.0},
        .rotation = {0.0, 0.0, 0.0},
        .scale = {1.0, 1.0, 1.0},
        .relativeToParent = true,
    }
);

if (auto* transform = ecs.getComponent<volt::ecs::TransformComponent>(entity)) {
    transform->position.x = 10.0;
}

ecs.destroyEntity(entity);
```

## UI

Create a retained UI hierarchy:

```cpp
auto root = std::make_shared<volt::ui::UIElement>();
root->size = {320.0f, 180.0f};
root->position = {40.0f, 40.0f};
root->style.backgroundColor = {0.08f, 0.12f, 0.18f, 1.0f};

root->addChild(std::make_shared<volt::ui::UIElement>());
```

`UIRenderer` resolves UI elements in screen space and supports scaling, anchors, z-index sorting, textures, pipelines, and shader overrides.

## Compiling Shaders

The included script compiles bgfx shader source into platform-specific `.bin` files:

```bash
scripts/compile_shaders.sh \
  path/to/shaders \
  --shaderc path/to/shaderc \
  --bgfx-src external/bgfx \
  --platform linux \
  --platform windows
```

Supported targets are `linux`, `windows`, `osx`, `ios`, and `android`.

Shader source files should use `vs_` and `fs_` prefixes. The script expects `varying.def.sc` in the shader directory or beside each shader. Compiled output is written to:

```text
<shader-directory>/compiled/<platform>/<shader-name>.bin
```

Volt loads `vs_<name>.bin` and `fs_<name>.bin` from `<VOLT_SHADER_PATH>/compiled/<platform>/`.

## Project Layout

```text
include/volt/       Public headers
src/core/           Window, input, and core implementation
src/graphics/       Renderer and graphics resources
src/ui/             Retained UI rendering
scripts/            Shader compilation utilities
external/           Git submodules
```

## Contributing

Contributions are welcome. Before submitting a pull request, please read the [Contributing Guide](docs/CONTRIBUTING.md).

1. Use C++20 consistently.
2. Keep public headers in `include/volt/`.
3. Keep third-party dependencies in `external/` as submodules.
4. Build with the intended graphics backend enabled.
5. Include reproducible steps for rendering, input, ECS, or UI changes.

