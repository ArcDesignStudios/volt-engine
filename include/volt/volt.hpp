/**
 * @file volt.hpp
 * @brief Top-level include for all primary headers
 */

#pragma once

// Config

#include "volt/volt_config.hpp"

// Core

#include "volt/core/log.hpp"
#include "volt/core/window.hpp"
#include "volt/core/input.hpp"
#include "volt/core/event.hpp"

// Graphics

#include "volt/graphics/renderer.hpp"
#include "volt/graphics/render_command.hpp"
#include "volt/graphics/vertex.hpp"
#include "volt/graphics/resource_manager.hpp"
#include "volt/graphics/shader.hpp"
#include "volt/graphics/command_buffer.hpp"
#include "volt/graphics/camera.hpp"
#include "volt/graphics/texture.hpp"
#include "volt/graphics/font.hpp"
#include "volt/graphics/text.hpp"
#include "volt/graphics/glb_loader.hpp"

// ECS

#include "volt/ecs/ecs.hpp"
#include "volt/ecs/core_components.hpp"
#include "volt/ecs/graphics_components.hpp"
#include "volt/ecs/ui_components.hpp"

// UI

#include "volt/ui/ui_element.hpp"
#include "volt/ui/ui_renderer.hpp"
#include "volt/ui/ui_types.hpp"

