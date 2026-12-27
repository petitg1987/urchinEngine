#pragma once

#include <array>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <UrchinCommon.h>

#include "resources/Resource.h"
#include "resources/font/GlyphAtlas.h"
#include "graphics/api/GraphicsApi.h"

struct FT_LibraryRec_;
struct FT_FaceRec_;
struct FT_GlyphSlotRec_;

namespace urchin {

    struct Glyph {
        unsigned int bitmapWidth;
        unsigned int bitmapHeight;
        int shiftX;
        int shiftY;
        int letterWidth;
        Point2<int> texturePosition; //position in pixel of the top left corner of the glyph in the texture
    };

    class Font final : public Resource {
        public:
            Font(std::string, std::string, unsigned int, const Vector3<float>&, bool);
            ~Font() override = default;

            unsigned int getFontSize() const;
            const Vector3<float>& getFontColor() const;

            const Glyph& getOrLoadGlyph(char32_t) const;
            const std::shared_ptr<Texture>& getTexture() const;
            unsigned int getSpaceBetweenLines() const;
            unsigned int getMaxCapitalHeight() const;
            unsigned int getCapitalReferenceHeight() const;

        private:
            struct LibraryDeleter {
                void operator()(FT_LibraryRec_*) const;
            };
            struct FaceDeleter {
                void operator()(FT_FaceRec_*) const;
            };

            void initializeLibrary();
            std::unique_ptr<FT_FaceRec_, FaceDeleter> loadFace(const std::string&) const;
            const FT_GlyphSlotRec_& renderGlyph(char32_t) const;
            int computeFallbackShiftY() const;
            Glyph loadGlyph(char32_t) const;
            std::vector<std::array<unsigned char, 4>> buildTexels() const;

            static constexpr unsigned int INITIAL_ATLAS_SIZE = 128;
            static constexpr char32_t CAPITAL_REFERENCE_CHARACTER = U'H';
            static constexpr char32_t FALLBACK_REFERENCE_CHARACTER = U'\u56FD'; //国: fills most of the height of the Chinese characters //TODO review

            std::string ttfFilename;
            std::string fallbackFilename;
            unsigned int fontSize;
            Vector3<float> fontColor;
            bool useMipmap;

            std::unique_ptr<FT_LibraryRec_, LibraryDeleter> library;
            std::unique_ptr<FT_FaceRec_, FaceDeleter> face;
            std::unique_ptr<FT_FaceRec_, FaceDeleter> fallbackFace;
            int capitalReferenceTop;
            unsigned int capitalReferenceHeight;
            int fallbackShiftY; //vertical shift to center the characters of the fallback face on the letter 'H' of the main face
            unsigned int spaceBetweenLines;
            unsigned int maxCapitalHeight;

            //cache filled on demand
            mutable std::unordered_map<char32_t, Glyph> glyphs;
            mutable GlyphAtlas glyphAtlas;
            mutable bool isTextureOutdated;
            mutable std::shared_ptr<Texture> texture;
    };

}
