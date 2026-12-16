#pragma once

#include <string>
#include <memory>

namespace volt::graphics {

    class ResourceManager;

    struct FontDescriptor {
        std::string fontName; // looks for VOLT_FONT_PATH/fontName.ttf
    };

    struct FontLetterInfo {
        float stepX = 0.0f; // amount of pixels to slide right after drawing
        int offsetX = 0; // horizontal nudge (px) from pen to letter left edge
        int offsetY = 0; // vertical nudge (px) from pen to letter top edge (negative = below line, positive = above)
        int width = 0; // px width of letter bounding box
        int height = 0; // px height of letter bounding box
    };

    class Font {

        private:

            friend class ResourceManager;

            struct Impl;
            std::unique_ptr<Impl> m_impl;

            explicit Font(const FontDescriptor& desc);


        public:

            ~Font();

            // disable copying

            Font(const Font&) = delete;
            Font& operator=(const Font&) = delete;

            // allowing moving

            Font(Font&&) noexcept;
            Font& operator=(Font&&) noexcept;

            [[nodiscard]] bool isValid() const {
                return m_impl != nullptr;
            }

            // converts a target pixel size into stb_truetype shrink multiplier
            [[nodiscard]] float getScale(float pxSize) const;

            // returns how many pixels down from the top of the image the invisible writing line sits
            [[nodiscard]] float getBaselineY(float scale) const;

            // returns a FontLetterInfo struct for a given letter and scale
            [[nodiscard]] FontLetterInfo getLetterInfo(char letter, float scale) const;

            // draws a single letter as an 8-bit grayscale mask into `buffer`
            // (0 = transparent, 255 = solid ink, 1-254 = smooth anti-aliased edge)
            void drawLetterMask(
                char letter,
                float scale,
                uint8_t* buffer,
                int width,
                int height
            ) const;
    };
}
