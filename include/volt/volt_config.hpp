#pragma once

#include <string>

#ifndef VOLT_LOG_ENABLE
    #define VOLT_LOG_ENABLE 1
#endif

#ifndef VOLT_SHADER_PATH
    #define VOLT_SHADER_PATH "shaders"
#endif

namespace volt {

    struct Config {
        
        std::string SHADER_PATH = VOLT_SHADER_PATH;

    };

    inline Config CONFIG{};

}
