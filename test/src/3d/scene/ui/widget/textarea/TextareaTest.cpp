#include <cppunit/TestSuite.h>
#include <cppunit/TestCaller.h>

#include "3d/scene/ui/widget/textarea/TextareaTest.h"
#include "AssertHelper.h"
using namespace urchin;

void TextareaTest::textCut() {
    auto uiRenderer = setupUiRenderer();
    auto textarea = Textarea::create(nullptr, Position(0.0f, 0.0f, PIXEL), Size(40.0f, 100.0f, PIXEL), "test");
    uiRenderer->addWidget(textarea);

    std::string textValue = "mmmmmm"; //textarea can only display 'mmm' on one line
    uiRenderer->onMouseMove(1.0, 1.0, 0.0, 0.0); //move mouse over textarea
    uiRenderer->onKeyPress(InputKey::LMB); //activate textarea
    for (char textLetter : textValue) {
        uiRenderer->onChar(static_cast<char32_t>(textLetter));
    }
    AssertHelper::assertUnsignedIntEquals(textarea->getTextWidget().getCutTextLines().size(), 2);
    AssertHelper::assertTrue(StringUtil::readUtf8String(textarea->getTextWidget().getCutTextLines()[0].text) == "mmm");
    AssertHelper::assertTrue(StringUtil::readUtf8String(textarea->getTextWidget().getCutTextLines()[1].text) == "mmm");

    float endOfLinePosX = textarea->getWidth() - 1.0f /* outline right */ - 10.0f /* scrollbar width */ - TextFieldConst::TEXT_AND_SCROLLBAR_SHIFT;
    uiRenderer->onMouseMove(endOfLinePosX, 1.0, 0.0, 0.0); //move mouse at end of first line
    uiRenderer->onKeyPress(InputKey::LMB); //place cursor at end of first line
    for (std::size_t i = 0; i < 3; ++i) {
        uiRenderer->onKeyPress(InputKey::DEL);
    }
    AssertHelper::assertUnsignedIntEquals(textarea->getTextWidget().getCutTextLines().size(), 1);
    AssertHelper::assertTrue(StringUtil::readUtf8String(textarea->getTextWidget().getCutTextLines()[0].text) == "mmm");

    uiRenderer->onChar('m');
    AssertHelper::assertUnsignedIntEquals(textarea->getTextWidget().getCutTextLines().size(), 2);
    AssertHelper::assertTrue(StringUtil::readUtf8String(textarea->getTextWidget().getCutTextLines()[0].text) == "mmm");
    AssertHelper::assertTrue(StringUtil::readUtf8String(textarea->getTextWidget().getCutTextLines()[1].text) == "m");
}

void TextareaTest::textCopyPaste() {
    auto uiRenderer = setupUiRenderer();
    auto textarea = Textarea::create(nullptr, Position(0.0f, 0.0f, PIXEL), Size(500.0f, 100.0f, PIXEL), "test");
    uiRenderer->addWidget(textarea);

    std::string textValue = "123";
    uiRenderer->onMouseMove(1.0, 1.0, 0.0, 0.0); //move mouse over textarea
    uiRenderer->onKeyPress(InputKey::LMB); //activate textarea
    for (char textLetter : textValue) {
        uiRenderer->onChar(static_cast<char32_t>(textLetter));
    }
    float endOfLinePosX = textarea->getWidth() - 1.0f /* outline right */ - 10.0f /* scrollbar width */ - TextFieldConst::TEXT_AND_SCROLLBAR_SHIFT;
    uiRenderer->onKeyPress(InputKey::CTRL_LEFT);
    uiRenderer->onKeyPress(InputKey::A); //select all
    uiRenderer->onKeyPress(InputKey::C); //copy
    uiRenderer->onKeyRelease(InputKey::CTRL_LEFT);
    uiRenderer->onMouseMove(endOfLinePosX, 1.0f, 0.0, 0.0); //move mouse at end of first line
    uiRenderer->onKeyPress(InputKey::LMB); //place cursor at end of first line
    uiRenderer->onKeyPress(InputKey::CTRL_LEFT);
    uiRenderer->onKeyPress(InputKey::V); //paste
    uiRenderer->onKeyRelease(InputKey::CTRL_LEFT);

    AssertHelper::assertStringEquals(textarea->getText(), "123123");
}

void TextareaTest::leftArrowWithSelection() {
    auto uiRenderer = setupUiRenderer();
    auto textarea = Textarea::create(nullptr, Position(0.0f, 0.0f, PIXEL), Size(500.0f, 100.0f, PIXEL), "test");
    uiRenderer->addWidget(textarea);

    uiRenderer->onMouseMove(1.0, 1.0, 0.0, 0.0); //move mouse over textarea
    AssertHelper::assertFalse(uiRenderer->onKeyPress(InputKey::LMB)); //activate textarea
    uiRenderer->onChar('a');
    uiRenderer->onChar('b');
    AssertHelper::assertTrue(uiRenderer->onKeyPress(InputKey::CTRL_LEFT));
    AssertHelper::assertFalse(uiRenderer->onKeyPress(InputKey::A)); //select all
    AssertHelper::assertTrue(uiRenderer->onKeyRelease(InputKey::CTRL_LEFT));
    AssertHelper::assertFalse(uiRenderer->onKeyPress(InputKey::ARROW_LEFT)); //cursor index at 0
    AssertHelper::assertTrue(uiRenderer->onKeyPress(InputKey::ARROW_LEFT)); //cursor index still at 0
    uiRenderer->onChar('c');

    AssertHelper::assertStringEquals(textarea->getText(), "cab");
}

void TextareaTest::gamepadVerticalNavigation() {
    auto uiRenderer = setupUiRenderer();
    auto textarea = Textarea::create(nullptr, Position(0.0f, 0.0f, PIXEL), Size(500.0f, 100.0f, PIXEL), "test");
    uiRenderer->addWidget(textarea);

    textarea->updateText("ab\ncd"); //cursor at end of second line
    textarea->updateGameControllerFocus(true);
    AssertHelper::assertFalse(uiRenderer->onKeyPress(InputKey::GAMEPAD_DPAD_UP)); //cursor at end of first line
    AssertHelper::assertTrue(uiRenderer->onKeyPress(InputKey::GAMEPAD_DPAD_UP)); //cursor still on first line: event propagated
    uiRenderer->onChar('x');
    AssertHelper::assertStringEquals(textarea->getText(), "abx\ncd");

    AssertHelper::assertFalse(uiRenderer->onKeyPress(InputKey::GAMEPAD_DPAD_DOWN)); //cursor on second line
    AssertHelper::assertTrue(uiRenderer->onKeyPress(InputKey::GAMEPAD_DPAD_DOWN)); //cursor still on second line: event propagated
}

void TextareaTest::lettersNotCutByContainer() {
    auto uiRenderer = setupUiRenderer();
    auto textarea = Textarea::create(nullptr, Position(0.0f, 0.0f, PIXEL), Size(500.0f, 60.0f, PIXEL), "test");
    uiRenderer->addWidget(textarea);
    const Text& text = textarea->getTextWidget();
    const Container& container = *text.getParentContainer();
    int containerTopY = container.getGlobalPositionY();
    int containerBottomY = containerTopY + (int)container.getHeight();

    textarea->updateText("É"); //accent is above the text widget
    const Glyph& accentedGlyph = text.getFont().getOrLoadGlyph(U'É');
    AssertHelper::assertTrue(accentedGlyph.shiftY > 0);
    AssertHelper::assertTrue(text.getGlobalPositionY() - accentedGlyph.shiftY >= containerTopY);

    textarea->updateText("a\nb\nc\nd\ne\ng"); //scrolled to the last line, bottom of 'g' is below the text widget
    AssertHelper::assertTrue(container.getScrollShiftY() < 0);
    const Glyph& lastGlyph = text.getFont().getOrLoadGlyph(U'g');
    int belowTextHeight = (int)lastGlyph.bitmapHeight - lastGlyph.shiftY - (int)text.getFont().getCapitalReferenceHeight();
    AssertHelper::assertTrue(belowTextHeight > 0);
    AssertHelper::assertTrue(text.getGlobalPositionY() + (int)text.getHeight() + belowTextHeight <= containerBottomY);
}

void TextareaTest::selectionCoversLines() {
    auto uiRenderer = setupUiRenderer();
    auto textarea = Textarea::create(nullptr, Position(0.0f, 0.0f, PIXEL), Size(500.0f, 100.0f, PIXEL), "test");
    uiRenderer->addWidget(textarea);
    textarea->updateText("ab\ncd");
    uiRenderer->onMouseMove(1.0, 1.0, 0.0, 0.0); //move mouse over textarea
    uiRenderer->onKeyPress(InputKey::LMB); //activate textarea
    uiRenderer->onKeyPress(InputKey::CTRL_LEFT);
    uiRenderer->onKeyPress(InputKey::A); //select all
    uiRenderer->onKeyRelease(InputKey::CTRL_LEFT);

    const Text& text = textarea->getTextWidget();
    const std::vector<std::shared_ptr<Widget>>& containerChildren = text.getParentContainer()->getChildren();
    const Widget& firstLineSelection = *containerChildren[containerChildren.size() - 2];
    const Widget& secondLineSelection = *containerChildren[containerChildren.size() - 1];

    int spaceAboveText = text.getGlobalPositionY() - firstLineSelection.getGlobalPositionY();
    int spaceBelowText = (secondLineSelection.getGlobalPositionY() + (int)secondLineSelection.getHeight()) - (text.getGlobalPositionY() + (int)text.getHeight());
    AssertHelper::assertTrue(spaceAboveText > 0);
    AssertHelper::assertIntEquals(spaceAboveText, spaceBelowText); //selection is centered on the text
    int spaceBetweenSelections = secondLineSelection.getGlobalPositionY() - (firstLineSelection.getGlobalPositionY() + (int)firstLineSelection.getHeight());
    AssertHelper::assertTrue(spaceBetweenSelections == 0 || spaceBetweenSelections == 1 /* rounding */);
}

std::unique_ptr<UIRenderer> TextareaTest::setupUiRenderer() {
    renderTarget = std::make_unique<OffscreenRender>("test", true, RenderTarget::NO_DEPTH_ATTACHMENT);
    renderTarget->setOutputSize(1920, 1080, 1, false);
    i18nService = std::make_unique<I18nService>();
    UISkinService::instance().setSkin("ui/skinDefinition.uda");

    return std::make_unique<UIRenderer>(1.0f, *renderTarget, *i18nService);
}

CppUnit::Test* TextareaTest::suite() {
    auto* suite = new CppUnit::TestSuite("TextareaTest");

    suite->addTest(new CppUnit::TestCaller("textCut", &TextareaTest::textCut));
    suite->addTest(new CppUnit::TestCaller("textCopyPaste", &TextareaTest::textCopyPaste));
    suite->addTest(new CppUnit::TestCaller("leftArrowWithSelection", &TextareaTest::leftArrowWithSelection));
    suite->addTest(new CppUnit::TestCaller("gamepadVerticalNavigation", &TextareaTest::gamepadVerticalNavigation));
    suite->addTest(new CppUnit::TestCaller("lettersNotCutByContainer", &TextareaTest::lettersNotCutByContainer));
    suite->addTest(new CppUnit::TestCaller("selectionCoversLines", &TextareaTest::selectionCoversLines));

    return suite;
}