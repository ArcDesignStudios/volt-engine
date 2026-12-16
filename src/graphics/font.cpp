#include "volt/graphics/font.hpp"

#include <filesystem>
#include <fstream>
#include <vector>
#include <utility>
#include <cstdint>

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>

#ifndef VOLT_FONT_PATH
#define VOLT_FONT_PATH ""
#endif

#include "volt/core/log.hpp"

namespace volt::graphics {

    struct Font::Impl {

        // underlying font handle
        stbtt_fontinfo stbFont{};

        // raw .ttf file bytes are stored in RAM for as long as Font parent exists
        std::vector<uint8_t> fileBytes; 
    };

    // define destruction operations in .cpp as compiler must see full impl def

    Font::~Font() = default;

    Font::Font(Font&&) noexcept = default;
    Font& Font::operator=(Font&&) noexcept = default;

    Font::Font(const FontDescriptor& desc)
    {
        if (desc.fontName.empty()) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Font creation failed - font name is empty!"
            );
            return;
        }

        // construct full filepath
        std::filesystem::path fullPath = std::filesystem::path(VOLT_FONT_PATH) / (desc.fontName + ".ttf");

        // Open the file in binary mode (don't alter newline bytes)
        std::ifstream file(fullPath, std::ios::binary | std::ios::ate);

        if (!file.is_open()) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Font creation failed - could not open `{}`!",
                fullPath.string()
            );
            return;
        }

        std::streamsize byteCount = file.tellg();
        if (byteCount <= 0) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Font creation failed - file `{}` is empty!",
                fullPath.string()
            );
            return;
        }

        // move file read to byte 0
        file.seekg(0, std::ios::beg);

        // allocate hidden impl struct and size byte vector to fit whole file
        auto impl = std::make_unique<Impl>();
        impl->fileBytes.resize(static_cast<size_t>(byteCount));

        // read the entire .ttf file into impl->fileBytes in one go
        if (!file.read(reinterpret_cast<char*>(impl->fileBytes.data()), byteCount)) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Font creation failed - error reading bytes from `{}`!",
                fullPath.string()
            );
            return;
        }

        int success = stbtt_InitFont(&impl->stbFont, impl->fileBytes.data(), 0);
        if (!success) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Font creation failed - `{}` is not a valid TrueType font!",
                fullPath.string()
            );
            return;
        }

        m_impl = std::move(impl);

        core::Logger::log(
            core::LogType::Info,
            false,
            "Loaded font `{}`",
            desc.fontName
        );
    }

    float Font::getScale(float pixelSize) const
    {
        if (!m_impl || pixelSize <= 0.0f) {
            return 0.0f;
        }

        // calculates the decimal mutipler to turn font into px units
        return stbtt_ScaleForPixelHeight(&m_impl->stbFont, pixelSize);
    }

    float Font::getBaselineY(float scale) const
    {
        if (!m_impl || scale <= 0.0f) {
            return 0.0f;
        }

        int rawAscent = 0;
        int rawDescent = 0;
        int rawLineGap = 0;

        stbtt_GetFontVMetrics(
            &m_impl->stbFont,
            &rawAscent,
            &rawDescent,
            &rawLineGap
        );

        // turn from internal font units into real pixels
        return static_cast<float>(rawAscent) * scale;
    }

    FontLetterInfo Font::getLetterInfo(char letter, float scale) const
    {
        FontLetterInfo info{};
        if (!m_impl || scale <= 0.0f) {
            return info;
        }

        // cast to unsigned chars to avoid negitive ints later
        int codepoint = static_cast<unsigned char>(letter);

        // find amount of pixels to slide right after this letter
        int rawStepX = 0;
        int rawLeftMargin = 0;

        stbtt_GetCodepointHMetrics(
            &m_impl->stbFont,
            codepoint,
            &rawStepX,
            &rawLeftMargin
        );

        info.stepX = static_cast<float>(rawStepX) * scale;

        // get letter bounding box

        int left = 0;
        int top = 0;
        int right = 0;
        int bottom = 0;
        
        stbtt_GetCodepointBitmapBox(
            &m_impl->stbFont,
            codepoint,
            scale,
            scale,
            &left,
            &top,
            &right,
            &bottom
        );

        info.offsetX = left;
        info.offsetY = top;
        info.width = right - left;
        info.height = bottom - top;

        return info;
    }

    void Font::drawLetterMask(
        char letter,
        float scale,
        uint8_t* buffer,
        int width,
        int height
    ) const
    {
        
        if (!m_impl || !buffer || width <=0 || height <= 0 || scale <= 0.0f) {
            return;
        }

        int codepoint = static_cast<unsigned char>(letter);

        // use stbtt to produce the 8bit bitmap
        stbtt_MakeCodepointBitmap(
            &m_impl->stbFont,
            buffer,
            width,
            height,
            width,
            scale,
            scale,
            codepoint
        );

    }
}
