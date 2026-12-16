#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

namespace volt::graphics {

    class Font;
    class Texture;

    struct TextBitmap {
        uint16_t width = 0;
        uint16_t height = 0;
        std::vector<uint8_t> pixels;
        
        [[nodiscard]] bool isValid() const
        {
            return width > 0 && height > 0 && !pixels.empty();
        }
    };

    class Text {

        public:

            Text() = delete; // make text class static only

            // measures `text` using `font` at `pixelSize` and bakes every letter into a bitmap
            [[nodiscard]] static TextBitmap renderToBitmap(
                const Font& font,
                std::string_view text,
                float pixelSize
            );

            // Checks if `texture` is compatible with text bitmaps and uploads `bitmap` into it.
            // Returns false if any check failed
            static bool uploadToTexture(
                const TextBitmap& bitmap,
                Texture& texture
            );

            // Calls renderToBitmap() followed by renderToTexture()
            static bool renderToTexture(
                const Font& font,
                Texture& texture,
                std::string_view text,
                float pixelSize
            );
        };
}
