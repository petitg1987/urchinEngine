#include <cppunit/TestSuite.h>
#include <cppunit/TestCaller.h>
#include <resources/font/GlyphAtlas.h>

#include "3d/resources/font/GlyphAtlasTest.h"
#include "AssertHelper.h"
using namespace urchin;

void GlyphAtlasTest::bitmapsPreservedWhenGrowing() {
    struct Bitmap {
        unsigned int width;
        unsigned int height;
        unsigned char value;
        Point2<int> position;
    };
    GlyphAtlas glyphAtlas(16, 1);

    std::vector<Bitmap> bitmaps;
    for (unsigned int i = 0; i < 250; ++i) {
        Bitmap bitmap{.width = 1 + (i * 7) % 23, .height = 1 + (i * 5) % 31, .value = (unsigned char)(i + 1), .position = {}};
        std::vector pixels((std::size_t)bitmap.width * bitmap.height, bitmap.value);
        bitmap.position = glyphAtlas.addBitmap(bitmap.width, bitmap.height, pixels).value();
        bitmaps.push_back(bitmap);
    }

    AssertHelper::assertTrue(glyphAtlas.getWidth() > 16 && glyphAtlas.getHeight() > 16); //Glyph atlas has grown
    for (const Bitmap& bitmap : bitmaps) {
        for (unsigned int y = (unsigned int)bitmap.position.Y; y < (unsigned int)bitmap.position.Y + bitmap.height; ++y) {
            for (unsigned int x = (unsigned int)bitmap.position.X; x < (unsigned int)bitmap.position.X + bitmap.width; ++x) {
                AssertHelper::assertTrue(glyphAtlas.getPixels()[(std::size_t)y * glyphAtlas.getWidth() + x] == bitmap.value);
            }
        }
    }
}

void GlyphAtlasTest::paddingBetweenBitmaps() {
    GlyphAtlas glyphAtlas(16, 2);
    std::vector<unsigned char> pixels(16, 255);

    Point2<int> position1 = glyphAtlas.addBitmap(4, 4, pixels).value();
    Point2<int> position2 = glyphAtlas.addBitmap(4, 4, pixels).value();
    Point2<int> position3 = glyphAtlas.addBitmap(4, 4, pixels).value();

    AssertHelper::assertTrue(position1 == Point2(0, 0));
    AssertHelper::assertTrue(position2 == Point2(6, 0));
    AssertHelper::assertTrue(position3 == Point2(0, 6));
    AssertHelper::assertUnsignedIntEquals(glyphAtlas.getWidth(), 16);
}

void GlyphAtlasTest::atlasFull() {
    constexpr unsigned int HALF_SIZE = GlyphAtlas::MAX_SIZE / 2;
    GlyphAtlas glyphAtlas(HALF_SIZE, 0);
    std::vector<unsigned char> pixels((std::size_t)HALF_SIZE * HALF_SIZE, 255);

    for (std::size_t i = 0; i < 4; ++i) {
        AssertHelper::assertTrue(glyphAtlas.addBitmap(HALF_SIZE, HALF_SIZE, pixels).has_value());
    }
    AssertHelper::assertFalse(glyphAtlas.addBitmap(HALF_SIZE, HALF_SIZE, pixels).has_value());
}

CppUnit::Test* GlyphAtlasTest::suite() {
    auto* suite = new CppUnit::TestSuite("GlyphAtlasTest");

    suite->addTest(new CppUnit::TestCaller("bitmapsPreservedWhenGrowing", &GlyphAtlasTest::bitmapsPreservedWhenGrowing));
    suite->addTest(new CppUnit::TestCaller("paddingBetweenBitmaps", &GlyphAtlasTest::paddingBetweenBitmaps));
    suite->addTest(new CppUnit::TestCaller("atlasFull", &GlyphAtlasTest::atlasFull));

    return suite;
}
