#include "volt/graphics/text.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "volt/core/log.hpp"
#include "volt/graphics/font.hpp"
#include "volt/graphics/texture.hpp"

namespace volt::graphics {

    TextBitmap Text::renderToBitmap(
        const Font& font,
        std::string_view text,
        float pixelSize
    )
    {
        TextBitmap bitmap{};

        // check if text is empty or requested size invaild
        if (text.empty() || pixelSize <= 0.0f) {
            return bitmap;
        }

        const float scale = font.getScale(pixelSize);
        if (scale <= 0.0f) {
            return bitmap;
        }

        const float rawBaselineY = font.getBaselineY(scale);

        // Measure string first ---------

        float cursorX = 0.0f;

        int minX = 0;
        int maxX = 0;
        int minY = 0;
        int maxY = static_cast<int>(std::ceil(rawBaselineY));

        for (char letter : text) {
            FontLetterInfo info = font.getLetterInfo(letter, scale);

            const int penX = static_cast<int>(std::floor(cursorX));
            const int baseY = static_cast<int>(std::ceil(rawBaselineY));

            const int letterLeft = penX + info.offsetX;
            const int letterRight = letterLeft + info.width;
            const int letterTop = baseY + info.offsetY;
            const int letterBottom = letterTop + info.height;

            // expand bounding box to fit this letters ink
            minX = std::min(minX, letterLeft);
            maxX = std::max(maxX, letterRight);
            minY = std::min(minY, letterTop);
            maxY = std::max(maxY, letterBottom);

            // side pen right for next character
            cursorX += info.stepX;
            maxX = std::max(maxX, static_cast<int>(std::ceil(cursorX)));
        }

        const int totalWidth = maxX - minX;
        const int totalHeight = maxY - minY;

        if (totalWidth <= 0 || totalHeight <= 0) {
            return bitmap;
        }

        // allocate final RGBA8 canvas (4 bytes per px)
        // init with 0 for transparent black

        bitmap.width = static_cast<uint16_t>(totalWidth);
        bitmap.height = static_cast<uint16_t>(totalHeight);
        bitmap.pixels.assign(static_cast<size_t>(totalWidth) * totalHeight * 4, 0);

        // if a letter poked left of 0X or above 0Y shift
        // shift starting pen pos inward so every pixel lands inside

        const int originX = -minX;
        const int baselineY = static_cast<int>(std::ceil(rawBaselineY)) - minY;

        // Rasterize and stamp each letter -------------

        std::vector<uint8_t> letterMask;

        cursorX = 0.0f;

        for (char letter : text) {

            FontLetterInfo info = font.getLetterInfo(letter, scale);

            // whitespace characters have no ink, so slide pen right and move on
            if (info.width > 0 && info.height > 0) {

                letterMask.assign(static_cast<size_t>(info.width) * info.height, 0);

                // draw letter into letter mask
                font.drawLetterMask(letter, scale, letterMask.data(), info.width, info.height);

                // top left pixel coords where this letter starts in bitmap.pixels

                const int dstStartX = originX + static_cast<int>(std::floor(cursorX)) + info.offsetX;
                const int dstStartY = baselineY + info.offsetY;

                // copy mask into RGBA8 texture
                for (int row = 0; row < info.height; ++row) {
                    for (int col = 0; col < info.width; ++ col) {
                        const uint8_t alpha = letterMask[row * info.width + col];

                        // skip transparent pixels
                        if (alpha == 0) {
                            continue;
                        }

                        const int dstX = dstStartX + col;
                        const int dstY = dstStartY + row;

                        // bounds check before writing
                        if (dstX < 0 || dstX >= totalWidth || dstY < 0 || dstY >= totalHeight) {
                            continue;
                        }

                        // calculate byte index of this character (4 bytes)
                        const size_t pixelIndex = (static_cast<size_t>(dstY) * totalWidth + dstX) * 4;

                        // write pure white with alpha controlled by font
                        bitmap.pixels[pixelIndex]     = 255;   // R (byte 1)
                        bitmap.pixels[pixelIndex + 1] = 255;   // G (byte 2)
                        bitmap.pixels[pixelIndex + 2] = 255;   // B (byte 3)
                        bitmap.pixels[pixelIndex + 3] = alpha; // A (byte 4)

                    }
                }
            }

            // advance pen horizontally to next character slot
            cursorX += info.stepX;
        }

        return bitmap;
    }

    bool Text::uploadToTexture(
        const TextBitmap& bitmap,
        Texture& texture
    )
    {
        
        if (!texture.isValid()) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Text::uploadToTexture() failed - target is invalid!"
            );
            return false;
        }

        if (texture.getType() != TextureType::Dynamic) {
            core::Logger::log(
                core::LogType::Error,
                true,
                "Text::uploadToTexture() failed - target must be TextureType::Dynamic!"
            );
            return false;
        }

        if (texture.getFormat() != TextureFormat::RGBA8) {
            core::Logger::log(
                core::LogType::Error,
                false,
                "Text::uploadToTexture() failed - target must be TextureFormat::RGBA8!"
            );
            return false;
        }

        const uint16_t texWidth = texture.getWidth();
        const uint16_t texHeight = texture.getHeight();

        // don't warn if text won't fit then clip it to texture bounds, clip it silently


        // exact match
        if (bitmap.isValid() && bitmap.width == texWidth && bitmap.height == texHeight) {
            texture.update(
                bitmap.pixels.data(),
                static_cast<uint32_t>(bitmap.pixels.size())
            );
            return true;
        }

        const size_t fullByteSize = static_cast<size_t>(texWidth) * texHeight * 4;
        std::vector<uint8_t> stagedPixels(fullByteSize, 0);

        if (bitmap.isValid()) {
            // only copy as many col + rows as the bitmap and texture both have
            const uint16_t copyWidth = std::min(bitmap.width, texWidth);
            const uint16_t copyHeight = std::min(bitmap.height, texHeight);

            const size_t copyRowBytes = static_cast<size_t>(copyWidth) * 4;
            const size_t srcStride = static_cast<size_t>(bitmap.width) * 4;
            const size_t dstStride = static_cast<size_t>(texWidth) * 4;

            // copy one horizontal row of pixels at a time
            for (uint16_t row = 0; row < copyHeight; ++row) {
                const uint8_t* srcRow = bitmap.pixels.data() + (row * srcStride);
                uint8_t* dstRow       = stagedPixels.data() + (row * dstStride);
                std::memcpy(dstRow, srcRow, copyRowBytes);
            }
        }

        // upload staged buffer to texture
        texture.update(
            stagedPixels.data(),
            static_cast<uint32_t>(stagedPixels.size())
        );

        return true;
    }

    bool Text::renderToTexture(
        const Font& font,
        Texture& texture,
        std::string_view text,
        float pixelSize
    )
    {
        TextBitmap bitmap = Text::renderToBitmap(font, text, pixelSize);
        return Text::uploadToTexture(bitmap, texture);
    }
}
