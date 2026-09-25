#pragma once

#include <cstdint>
#include <fstream>
#include <ios>
#include <memory>
#include <string>
#include <filesystem>
#include <string_view>

#include <bgfx/bgfx.h>

#include "volt/core/log.hpp"
#include "volt/volt_config.hpp"

namespace volt::graphics {

    struct ShaderDescriptor {
        std::string shaderName;
    };

    namespace ShaderUtils {

        enum class ShaderComponentType : uint8_t {
            Vertex,
            Fragment
        };

        // query: the name of the shader as a whole
        [[nodiscard]] static std::string getShaderFolderPath()
        {
            // get platform
            std::string platform;

            #if defined(_WIN32) || defined(_WIN64)
                platform = "windows";
            #elif defined(__APPLE__)
                #include <TargetConditionals.h>
                #if TARGET_OS_IPHONE
                    platform = "ios";
                #else
                    platform = "osx";
                #endif
            #elif defined(__ANDROID__)
                platform = "android";
            #elif defined(__linux__)
                platform = "linux";
            #else
                core::Logger::log(
                    core::LogType::Warning,
                    true,
                    "Unable to load shader `{}` - invalid platform!",
                    query
                );
                return "";
            #endif

            // combine base shader directory, "compiled", and platform subfolder
            std::filesystem::path platformDir = std::filesystem::path(CONFIG.SHADER_PATH) / "compiled" / platform;

            return platformDir.string();
        }

        // Returns a file path for a shader file from a name (query) of the whole shader and a type
        // Returns "" if not found. Auto appends the .bin extension.
        [[nodiscard]] static std::string getShaderComponentFilePath(std::string_view query, ShaderComponentType type)
        {
            // get folder path
            std::string folder = getShaderFolderPath();

            // issue already logged just cascade it up
            if (folder == "") {
                return folder;
            }

            // get file prefix
            std::string prefix;
            switch (type) {
                case ShaderComponentType::Vertex:
                    prefix = "vs_";
                    break;

                case ShaderComponentType::Fragment:
                    prefix = "fs_";
                    break;

                default:
                    core::Logger::log(
                        core::LogType::Warning,
                        true,
                        "Unable to load shader `{}` - invaild component type ({}) specified!",
                        query,
                        static_cast<int>(type)
                    );
                    return "";

            }

            std::filesystem::path file_name = prefix + std::string(query) + ".bin";

            // combine everything and add the .bin extension
            std::string file_path = (std::filesystem::path(folder) / file_name).string();

            // return as string
            return file_path;

        }

        static bgfx::ShaderHandle loadShaderFile(std::string_view path) {

            // issue already logged just cascade it up
            if (std::string(path) == "") {
                return BGFX_INVALID_HANDLE;
            }

            // open file
            std::ifstream file(std::string(path), std::ios::binary | std::ios::ate);
            if (!file.is_open()) {
                core::Logger::log(
                    core::LogType::Warning,
                    true,
                    "Unable to load shader, unable to load binary at `{}` - (file missing?)!",
                    path
                );
                return BGFX_INVALID_HANDLE;
            }

            const std::streamsize size = file.tellg();
            file.seekg(0, std::ios::beg);

            // allocate memory for bgfx allocator (+1 for \0) and create the shader
            std::vector<char> buffer(static_cast<size_t>(size) + 1);
            if (file.read(buffer.data(), size)) {
                buffer[size] = '\0';
                const bgfx::Memory* mem = bgfx::copy(buffer.data(), static_cast<uint32_t>(buffer.size()));
                return bgfx::createShader(mem);
            }

            // log if failed
            core::Logger::log(
                    core::LogType::Warning,
                    true,
                    "Unable to load shader, unable to read binary at `{}`!",
                    path
                );
            return BGFX_INVALID_HANDLE;
        }

    }

    class Shader {

        private:

            friend class ResourceManager;
            friend class Renderer;

            bgfx::ProgramHandle m_handle = BGFX_INVALID_HANDLE;

            explicit Shader(const ShaderDescriptor& desc)
            {

                // vertex shader
                bgfx::ShaderHandle vsh = ShaderUtils::loadShaderFile(
                    ShaderUtils::getShaderComponentFilePath(
                        desc.shaderName,
                        ShaderUtils::ShaderComponentType::Vertex
                    )
                );

                // fragment shader
                bgfx::ShaderHandle fsh = ShaderUtils::loadShaderFile(
                    ShaderUtils::getShaderComponentFilePath(
                        desc.shaderName,
                        ShaderUtils::ShaderComponentType::Fragment
                    )
                );

                if (bgfx::isValid(vsh) && bgfx::isValid(fsh)) {
                    // pass true so individual shader handles are destroyed at cleanup
                    m_handle = bgfx::createProgram(vsh, fsh, true);
                } 
                else {

                    if (bgfx::isValid(vsh)) {
                        bgfx::destroy(vsh);
                    }

                    if (bgfx::isValid(fsh)) {
                        bgfx::destroy(fsh);

                    }
                    core::Logger::log(
                        core::LogType::Warning,
                        true,
                        "Failed to create shader `{}` - invaild components!",
                        desc.shaderName
                    );
                }

            }

            [[nodiscard]] std::unique_ptr<Shader> create(const ShaderDescriptor& desc)
            {
                return std::unique_ptr<Shader>(new Shader(desc));
            }

            void destroy()
            {
                if (bgfx::isValid(m_handle)) {
                    bgfx::destroy(m_handle);
                    m_handle = BGFX_INVALID_HANDLE;
                }
            }

            [[nodiscard]] bgfx::ProgramHandle getHandle() const 
            {
                return m_handle;
            }

            [[nodiscard]] bool isValid() const
            {
                return bgfx::isValid(m_handle);
            }

            // disable copy
            Shader(const Shader&) = delete;
            Shader& operator=(const Shader&) = delete;

            // enable move
            Shader(Shader&& other) noexcept : m_handle(other.m_handle) {
                other.m_handle = BGFX_INVALID_HANDLE;
            }

            Shader& operator=(Shader&& other) noexcept {
                if (this != &other) {
                    destroy();
                    m_handle = other.m_handle;
                    other.m_handle = BGFX_INVALID_HANDLE;
                }
                return *this;
            }

        public:

            ~Shader()
            {
                destroy();
            }

    };

}
