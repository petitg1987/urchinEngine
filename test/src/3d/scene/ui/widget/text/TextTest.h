#pragma once

#include <memory>
#include <cppunit/TestFixture.h>
#include <cppunit/Test.h>
#include <Urchin3dEngine.h>

class TextTest final : public CppUnit::TestFixture {
    public:
        static CppUnit::Test* suite();

        void twoLines();
        void cutWord();
        void cutMiddleWord();
        void emptyLineAndCut();
        void centerAlignment();
        void fontTextureReplaced();
        void fallbackFont();
        void fallbackFontVerticalCenter();
        void mainFontWithCjkCharacters();
        void singleLineHeight();
        void multiLinesHeight();

    private:
        std::unique_ptr<urchin::UIRenderer> setupUiRenderer();

        std::unique_ptr<urchin::OffscreenRender> renderTarget;
        std::unique_ptr<urchin::I18nService> i18nService;
};
