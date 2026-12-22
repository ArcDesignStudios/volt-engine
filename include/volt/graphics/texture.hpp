#pragma once

#include <cstdint>

#include <bgfx/bgfx.h>

namespace volt::graphics {

    class ResourceManager;
    class Renderer;

    enum class TextureType : uint8_t {
        Static = 0, // Immutable at creation
        Dynamic = 1 // Mutable Texture, Texture::update() call allowed
    };

    enum class TextureFormat : uint8_t {
        R8 = 0, // 1 byte per pixel (single channel data)
        RG8 = 1, // 2 bytes per pixel (dual channel data)
        RGBA8 = 2,  // 4 bytes per pixel (red, green, blue, alpha)
        BGRA8 = 3   // 4 bytes per pixel (blue, green, red, alpha)
    };

    enum class TextureFilter : uint8_t {
        Linear = 0, // Smooth bilinear interpolation (anti-aliased)   
        Point = 1   // Nearest-neighbor sampling (sharp edges)
    };

    enum class TextureWrap : uint8_t {
        Clamp = 0, // keep within the [0, 1] UV range
        Repeat = 1 // tile texture seamlessly
    };

    struct TextureDescriptor {
        uint16_t width = 0;
        uint16_t height = 0;

        TextureFormat format = TextureFormat::RGBA8;
        TextureFilter filter = TextureFilter::Linear;
        TextureWrap wrap = TextureWrap::Clamp;
        TextureType type = TextureType::Static;

        const void* data = nullptr; // optional data to fill texture with on creation
        uint32_t dataSize = 0;

    };

    class Texture {

        private:

            friend class ResourceManager;
            friend class Renderer;

            bgfx::TextureHandle m_handle = BGFX_INVALID_HANDLE;

            uint16_t m_width = 0;
            uint16_t m_height = 0;

            TextureFormat m_format = TextureFormat::RGBA8;
            TextureType m_type = TextureType::Static;

            explicit Texture(const TextureDescriptor& desc);

            // converts TextureFormat into bgfx internal texture format
            static bgfx::TextureFormat::Enum toBGFXFormat(TextureFormat format);

            // combines filter and wrap settings into bgfx sampler flags
            static uint64_t buildBGFXFlags(TextureFilter filter, TextureWrap wrap);

            // releases gpu resources
            void destroy();

        public:

            ~Texture();

            // Prevent copying
            Texture(const Texture&) = delete;
            Texture& operator=(const Texture&) = delete;

            // Allow moving of the GPU handle

            Texture(Texture&& other) noexcept
                : m_handle(other.m_handle),
                  m_width(other.m_width),
                  m_height(other.m_height),
                  m_format(other.m_format),
                  m_type(other.m_type)
            {
                other.m_handle = BGFX_INVALID_HANDLE;
                other.m_width = 0;
                other.m_height = 0;
            }

            Texture& operator=(Texture&& other) noexcept
            {
                if (this != &other) {
                    destroy();

                    m_handle = other.m_handle;
                    m_width = other.m_width;
                    m_height = other.m_height;
                    m_format = other.m_format;
                    m_type = other.m_type;

                    other.m_handle = BGFX_INVALID_HANDLE;
                    other.m_width = 0;
                    other.m_height = 0;
                }
                return *this;
            }

            // uploads new data to a dynamic texture (full texture per default, or a portion)
            void update(
                const void* data,
                uint32_t dataSize,
                uint16_t x = 0,
                uint16_t y = 0,
                uint16_t width = 0,
                uint16_t height = 0
            );

            [[nodiscard]] uint16_t getWidth() const {
                return m_width;
            }

            [[nodiscard]] uint16_t getHeight() const {
                return m_height;
            }

            [[nodiscard]] TextureFormat getFormat() const {
                return m_format;
            }

            [[nodiscard]] TextureType getType() const {
                return m_type;
            }

            [[nodiscard]] bool isValid() const {
                return bgfx::isValid(m_handle);
            }
    };
}
