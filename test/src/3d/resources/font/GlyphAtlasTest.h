#pragma once

#include <cppunit/TestFixture.h>
#include <cppunit/Test.h>

class GlyphAtlasTest final : public CppUnit::TestFixture {
    public:
        static CppUnit::Test* suite();

        void bitmapsPreservedWhenGrowing();
        void paddingBetweenBitmaps();
        void atlasFull();
};
