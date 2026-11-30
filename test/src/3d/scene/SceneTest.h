#pragma once

#include <cppunit/TestFixture.h>
#include <cppunit/Test.h>

class SceneTest final : public CppUnit::TestFixture {
    public:
        static CppUnit::Test* suite();

        void testModeRenderers();
        void testModeLastInputDevice();
};
