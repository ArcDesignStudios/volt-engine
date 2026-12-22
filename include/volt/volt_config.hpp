#pragma once

#include <cstddef>
#include <string>

// third party config

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLM_FORCE_LEFT_HANDED

// volt config

#ifndef VOLT_LOG_ENABLE
    #define VOLT_LOG_ENABLE 1
#endif

#ifndef VOLT_SHADER_PATH
    #define VOLT_SHADER_PATH "shaders"
#endif

#ifndef VOLT_RENDER_COMMAND_INIT_ALLOC_SIZE
    #define VOLT_RENDER_COMMAND_INIT_ALLOC_SIZE 10000
#endif

namespace volt {

    struct Config {
        
        std::string SHADER_PATH = VOLT_SHADER_PATH;
        size_t RENDER_COMMAND_INIT_ALLOC_SIZE = VOLT_RENDER_COMMAND_INIT_ALLOC_SIZE;

    };

    inline Config CONFIG{};

}
