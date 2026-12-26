#pragma once

#include <optional>
#include <span>
#include <vector>
#include <UrchinCommon.h>

namespace urchin {

    class GlyphAtlas {
        public:
            static constexpr unsigned int MAX_SIZE = 8192;

            GlyphAtlas(unsigned int, unsigned int);

            std::optional<Point2<int>> addBitmap(unsigned int, unsigned int, std::span<const unsigned char>);

            unsigned int getWidth() const;
            unsigned int getHeight() const;
            std::span<const unsigned char> getPixels() const;

        private:
            struct Shelf {
                unsigned int positionY;
                unsigned int height;
                unsigned int usedWidth;
            };

            std::optional<Point2<int>> findPosition(unsigned int, unsigned int);
            bool grow();

            unsigned int padding; //empty space between the glyphs to avoid color bleeding due to the linear filtering and the mipmap
            unsigned int width;
            unsigned int height;
            std::vector<unsigned char> pixels;
            std::vector<Shelf> shelves;
    };

}
