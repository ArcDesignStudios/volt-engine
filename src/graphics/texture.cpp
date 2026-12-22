#include "volt/graphics/texture.hpp"

namespace volt::graphics {

    Texture::Texture(const TextureDescriptor& desc)
        : m_width(desc.width),
          m_height(desc.height),
          m_format(desc.format),
          m_type(desc.type)
    {
        // guard against zero sized dimensions
        if (m_width == 0 || m_height == 0) {
            return;
        }

        // copy inital data into memory if provided
        const bgfx::Memory* mem = nullptr;
        if (desc.data != nullptr && desc.dataSize > 0) {
            mem = bgfx::copy(desc.data, desc.dataSize);
        };

        // allocated a 2d texture with 1 mip level
        m_handle = bgfx::createTexture2D(
            m_width,
            m_height,
            false,
            1,
            this->toBGFXFormat(m_format),
            this->buildBGFXFlags(desc.filter, desc.wrap),
            mem
        );
    }

    bgfx::TextureFormat::Enum Texture::toBGFXFormat(TextureFormat format)
    {
        switch (format) {
            case TextureFormat::R8:    return bgfx::TextureFormat::R8;
            case TextureFormat::RG8:   return bgfx::TextureFormat::RG8;
            case TextureFormat::BGRA8: return bgfx::TextureFormat::BGRA8;
            case TextureFormat::RGBA8:
            default:                   return bgfx::TextureFormat::RGBA8;
        }
    }

    uint64_t Texture::buildBGFXFlags(TextureFilter filter, TextureWrap wrap)
    {
        uint64_t flags = BGFX_TEXTURE_NONE;

        if (filter == TextureFilter::Point) {
            flags |= BGFX_SAMPLER_POINT;
        }

        if (wrap == TextureWrap::Clamp) {
            flags |= (BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
        }

        return flags;
    }

    void Texture::destroy()
    {
        if (bgfx::isValid(m_handle)) {
            bgfx::destroy(m_handle);
            m_handle = BGFX_INVALID_HANDLE;
        }
    }

    Texture::~Texture()
    {
        this->destroy();
    }

    void Texture::update(
        const void* data,
        uint32_t dataSize,
        uint16_t x,
        uint16_t y,
        uint16_t width,
        uint16_t height
    )
    {
        // make sure this texture supports updates
        if (m_type != TextureType::Dynamic || !bgfx::isValid(m_handle)) {
            return;
        }

        // exit early for bad data to keep valid texture state
        if (data == nullptr || dataSize == 0) {
            return;
        }

        // default to updating the full texture dimensions if width/height are missing
        const uint16_t updateWidth = (width == 0) ? m_width : width;
        const uint16_t updateHeight = (height == 0) ? m_height : height;

        // keep updates within bounds
        if (x + updateWidth > m_width || y + updateHeight > m_height) {
            return;
        }

        bgfx::updateTexture2D(
            m_handle,
            0,
            0,
            x,
            y,
            updateWidth,
            updateHeight,
            bgfx::copy(data, dataSize)
        );

    }
    


}
