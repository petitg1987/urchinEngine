#pragma once

#include <memory>
#include <cppunit/TestFixture.h>
#include <cppunit/Test.h>
#include <Urchin3dEngine.h>

class TextareaTest final : public CppUnit::TestFixture {
    public:
        static CppUnit::Test* suite();

        void textCut();
        void textCopyPaste();
        void leftArrowWithSelection();
        void gamepadVerticalNavigation();
        void lettersNotCutByContainer();
        void selectionCoversLines();

    private:
        std::unique_ptr<urchin::UIRenderer> setupUiRenderer();

        std::unique_ptr<urchin::OffscreenRender> renderTarget;
        std::unique_ptr<urchin::I18nService> i18nService;
};
