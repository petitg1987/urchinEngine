#include <algorithm>
#include <cassert>
#include <stdexcept>
#include <utility>
#include <ft2build.h>
#include FT_FREETYPE_H

#include "resources/font/Font.h"

namespace urchin {

    Font::Font(std::string ttfFilename, unsigned int fontSize, const Vector3<float>& fontColor, bool useMipmap) :
            ttfFilename(std::move(ttfFilename)),
            fontSize(fontSize),
            fontColor(fontColor),
            useMipmap(useMipmap),
            bitmapTopA(0),
            spaceBetweenLines(0),
            height(0),
            glyphAtlas(INITIAL_ATLAS_SIZE, std::clamp(fontSize / 8u, 2u, 8u)),
            isTextureOutdated(true) {
        loadFace();

        spaceBetweenLines = MathFunction::roundToUInt((float)face->size->metrics.height / 64.0f);
        renderGlyph(U'A');
        bitmapTopA = face->glyph->bitmap_top;

        //preload the most common characters to avoid many updates of the texture
        for (char32_t character = U' ' /* ASCII 20 */; character <= U'~' /* ASCII 126 */; ++character) {
            getOrLoadGlyph(character);
        }

        for (char32_t character = U'A'; character <= U'Z'; ++character) {
            height = std::max(height, getOrLoadGlyph(character).bitmapHeight);
        }
    }

    void Font::LibraryDeleter::operator()(FT_LibraryRec_* library) const {
        FT_Done_FreeType(library);
    }

    void Font::FaceDeleter::operator()(FT_FaceRec_* face) const {
        FT_Done_Face(face);
    }

    void Font::loadFace() {
        FT_Library ftLibrary;
        if (FT_Init_FreeType(&ftLibrary)) {
            throw std::runtime_error("Error of initialization of FreeType, filename: " + ttfFilename + ".");
        }
        library.reset(ftLibrary);

        FT_Face ftFace;
        int error = FT_New_Face(library.get(), ttfFilename.c_str(), 0, &ftFace);
        if (error != 0) {
            throw std::runtime_error("The font file is an invalid format or doesn't exist, filename: " + ttfFilename + ", error id: " + std::to_string(error) + ".");
        }
        face.reset(ftFace);

        if (FT_Set_Pixel_Sizes(face.get(), 0, fontSize)) {
            throw std::runtime_error("Error of specification of the size, filename: " + ttfFilename + ".");
        }
    }

    void Font::renderGlyph(char32_t unicodeCharacter) const {
        FT_UInt glyphIndex = FT_Get_Char_Index(face.get(), unicodeCharacter);
        if (FT_Load_Glyph(face.get(), glyphIndex, FT_LOAD_DEFAULT)) {
            throw std::runtime_error("Error with the loading of the glyph " + std::to_string(unicodeCharacter) + ", filename: " + ttfFilename + ".");
        }
        if (FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL)) {
            throw std::runtime_error("Error of render with the glyph " + std::to_string(unicodeCharacter) + ", filename: " + ttfFilename + ".");
        }
    }

    Glyph Font::loadGlyph(char32_t unicodeCharacter) const {
        renderGlyph(unicodeCharacter);

        const FT_Bitmap& bitmap = face->glyph->bitmap;
        Glyph glyph{};
        glyph.bitmapWidth = bitmap.width;
        glyph.bitmapHeight = bitmap.rows;
        glyph.shiftX = face->glyph->bitmap_left;
        glyph.shiftY = face->glyph->bitmap_top - bitmapTopA;
        glyph.letterWidth = (int)(face->glyph->advance.x >> 6);
        glyph.letterHeight = (int)bitmap.rows;

        if (glyph.bitmapWidth > 0 && glyph.bitmapHeight > 0) {
            assert(bitmap.pitch >= 0);
            std::vector<unsigned char> pixels((std::size_t)glyph.bitmapWidth * glyph.bitmapHeight);
            for (std::size_t row = 0; row < glyph.bitmapHeight; ++row) {
                const unsigned char* sourceRowStart = bitmap.buffer + row * (unsigned int)bitmap.pitch;
                std::copy_n(sourceRowStart, glyph.bitmapWidth, pixels.begin() + (std::ptrdiff_t)(row * glyph.bitmapWidth));
            }

            std::optional<Point2<int>> texturePosition = glyphAtlas.addBitmap(glyph.bitmapWidth, glyph.bitmapHeight, pixels);
            if (texturePosition.has_value()) {
                glyph.texturePosition = texturePosition.value();
                isTextureOutdated = true;
            } else {
                Logger::instance().logError("No more space to load the glyph " + std::to_string(unicodeCharacter) + " for font: " + ttfFilename + ", size: " + std::to_string(fontSize));
                glyph.bitmapWidth = 0; //keep the letter size but display nothing
                glyph.bitmapHeight = 0;
            }
        }
        return glyph;
    }

    unsigned int Font::getFontSize() const {
        return fontSize;
    }

    const Vector3<float>& Font::getFontColor() const {
        return fontColor;
    }

    const Glyph& Font::getOrLoadGlyph(char32_t unicodeCharacter) const {
        auto itFind = glyphs.find(unicodeCharacter);
        if (itFind == glyphs.end()) {
            itFind = glyphs.try_emplace(unicodeCharacter, loadGlyph(unicodeCharacter)).first;
        }
        return itFind->second;
    }

    /**
     * Provide a texture containing all the glyphs loaded so far.
     * The texture is updated when it is big enough for the new glyphs. Otherwise, it is replaced by a bigger one: the user must retrieve it again.
     */
    const std::shared_ptr<Texture>& Font::getTexture() const {
        if (isTextureOutdated) {
            std::vector<std::array<unsigned char, 4>> texels = buildTexels();
            if (texture && texture->getWidth() == glyphAtlas.getWidth() && texture->getHeight() == glyphAtlas.getHeight()) {
                texture->updateData(texels.data());
            } else {
                TransparencyData transparencyData = TransparencyData::buildFromAlpha8Bits(0, 255);
                texture = Texture::build(ttfFilename, glyphAtlas.getWidth(), glyphAtlas.getHeight(), TextureFormat::RGBA_8_UINT_NORM, texels.data(), transparencyData, TextureDataType::INT_8);
                if (useMipmap) {
                    texture->enableMipmap();
                }
            }
            isTextureOutdated = false;
        }
        return texture;
    }

    std::vector<std::array<unsigned char, 4>> Font::buildTexels() const {
        std::array fontColorRgba = {
            static_cast<unsigned char>(fontColor.X * 255), static_cast<unsigned char>(fontColor.Y * 255),
            static_cast<unsigned char>(fontColor.Z * 255), static_cast<unsigned char>(0)
        };

        std::span<const unsigned char> pixels = glyphAtlas.getPixels();
        std::vector texels(pixels.size(), fontColorRgba);
        for (std::size_t i = 0; i < pixels.size(); ++i) {
            texels[i][3] = pixels[i];
        }
        return texels;
    }

    unsigned int Font::getSpaceBetweenLines() const {
        return spaceBetweenLines;
    }

    unsigned int Font::getHeight() const {
        return height;
    }

}
