#include <algorithm>
#include <cassert>

#include "resources/font/GlyphAtlas.h"

namespace urchin {

    GlyphAtlas::GlyphAtlas(unsigned int initialSize, unsigned int padding) :
            padding(padding),
            width(initialSize),
            height(initialSize),
            pixels((std::size_t)initialSize * initialSize, 0) {
        assert(initialSize > 0 && initialSize <= MAX_SIZE);
    }

    std::optional<Point2<int>> GlyphAtlas::addBitmap(unsigned int bitmapWidth, unsigned int bitmapHeight, std::span<const unsigned char> bitmap) {
        assert(bitmap.size() == (std::size_t)bitmapWidth * bitmapHeight);
        std::optional<Point2<int>> position = findPosition(bitmapWidth + padding, bitmapHeight + padding);
        while (!position.has_value()) {
            if (!grow()) {
                return std::nullopt;
            }
            position = findPosition(bitmapWidth + padding, bitmapHeight + padding);
        }

        for (std::size_t row = 0; row < bitmapHeight; ++row) {
            std::size_t destinationIndex = ((std::size_t)position->Y + row) * width + (std::size_t)position->X;
            std::ranges::copy(bitmap.subspan(row * bitmapWidth, bitmapWidth), pixels.begin() + (std::ptrdiff_t)destinationIndex);
        }
        return position;
    }

    std::optional<Point2<int>> GlyphAtlas::findPosition(unsigned int requiredWidth, unsigned int requiredHeight) {
        Shelf* bestShelf = nullptr;
        for (Shelf& shelf : shelves) {
            if (shelf.height >= requiredHeight && shelf.usedWidth + requiredWidth <= width && (!bestShelf || shelf.height < bestShelf->height)) {
                bestShelf = &shelf;
            }
        }

        unsigned int shelvesHeight = shelves.empty() ? 0 : shelves.back().positionY + shelves.back().height;
        bool canAddShelf = requiredWidth <= width && shelvesHeight + requiredHeight <= height;
        bool isShelfTooHigh = bestShelf && bestShelf->height > requiredHeight + requiredHeight / 2;
        if (canAddShelf && (!bestShelf || isShelfTooHigh)) {
            shelves.push_back(Shelf{.positionY = shelvesHeight, .height = requiredHeight, .usedWidth = 0});
            bestShelf = &shelves.back();
        }

        if (!bestShelf) {
            return std::nullopt;
        }
        Point2 position((int)bestShelf->usedWidth, (int)bestShelf->positionY);
        bestShelf->usedWidth += requiredWidth;
        return position;
    }

    bool GlyphAtlas::grow() {
        if (height < width) {
            height = std::min(height * 2, MAX_SIZE);
            pixels.resize((std::size_t)width * height, 0);
            return true;
        } else if (width < MAX_SIZE) {
            unsigned int newWidth = std::min(width * 2, MAX_SIZE);
            std::vector<unsigned char> newPixels((std::size_t)newWidth * height, 0);
            for (std::size_t row = 0; row < height; ++row) {
                std::copy_n(pixels.begin() + (std::ptrdiff_t)(row * width), width, newPixels.begin() + (std::ptrdiff_t)(row * newWidth));
            }
            pixels = std::move(newPixels);
            width = newWidth;
            return true;
        }
        return false;
    }

    unsigned int GlyphAtlas::getWidth() const {
        return width;
    }

    unsigned int GlyphAtlas::getHeight() const {
        return height;
    }

    std::span<const unsigned char> GlyphAtlas::getPixels() const {
        return pixels;
    }

}
