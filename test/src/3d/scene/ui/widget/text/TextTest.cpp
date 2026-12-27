#include <cppunit/TestSuite.h>
#include <cppunit/TestCaller.h>

#include "3d/scene/ui/widget/text/TextTest.h"
#include "AssertHelper.h"
using namespace urchin;

void TextTest::twoLines() {
    auto uiRenderer = setupUiRenderer();
    auto text = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", "mmm\nmmm");
    uiRenderer->addWidget(text);

    AssertHelper::assertUnsignedIntEquals(text->getCutTextLines().size(), 2);
    AssertHelper::assertTrue(StringUtil::readUtf8String(text->getCutTextLines()[0].text) == "mmm");
    AssertHelper::assertTrue(text->getCutTextLines()[0].cutType == TextCutType::CLASSIC);
    AssertHelper::assertTrue(StringUtil::readUtf8String(text->getCutTextLines()[1].text) == "mmm");
    AssertHelper::assertTrue(text->getCutTextLines()[1].cutType == TextCutType::CLASSIC);

    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(0), 0); //first char
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(4), 4); //first char of second line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(7), 7); //last char

    AssertHelper::assertUnsignedIntEquals(text->cutTextIndexToBaseTextIndex(0), 0); //first char
    AssertHelper::assertUnsignedIntEquals(text->cutTextIndexToBaseTextIndex(4), 4); //first char of second line
    AssertHelper::assertUnsignedIntEquals(text->cutTextIndexToBaseTextIndex(7), 7); //last char

    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(2), 3); //second char of first line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(3), 3); //last char of first line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(4), 7); //first char of second line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(7), 7); //last char of second line
}

void TextTest::cutWord() {
    auto uiRenderer = setupUiRenderer();
    auto text = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", "aaa bbb");
    text->setMaxWidth(28.0f, PIXEL); //cut after 'aaa'
    uiRenderer->addWidget(text);

    AssertHelper::assertUnsignedIntEquals(text->getCutTextLines().size(), 2);
    AssertHelper::assertTrue(StringUtil::readUtf8String(text->getCutTextLines()[0].text) == "aaa");
    AssertHelper::assertTrue(text->getCutTextLines()[0].cutType == TextCutType::WORD);
    AssertHelper::assertTrue(StringUtil::readUtf8String(text->getCutTextLines()[1].text) == "bbb");
    AssertHelper::assertTrue(text->getCutTextLines()[1].cutType == TextCutType::CLASSIC);

    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(0), 0); //first char
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(3), 3); //last char of first line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(4), 4); //first char of second line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(7), 7); //last char

    AssertHelper::assertUnsignedIntEquals(text->cutTextIndexToBaseTextIndex(0), 0); //first char
    AssertHelper::assertUnsignedIntEquals(text->cutTextIndexToBaseTextIndex(3), 3); //last char of first line
    AssertHelper::assertUnsignedIntEquals(text->cutTextIndexToBaseTextIndex(4), 4); //first char of second line
    AssertHelper::assertUnsignedIntEquals(text->cutTextIndexToBaseTextIndex(7), 7); //last char

    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(2), 3); //second char of first line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(3), 3); //last char of first line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(4), 7); //first char of second line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(7), 7); //last char of second line
}

void TextTest::cutMiddleWord() {
    auto uiRenderer = setupUiRenderer();
    auto text = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", "aaabbb");
    text->setMaxWidth(20.0f, PIXEL); //cut after 'aaa' (letter 'a' width: 5 pixel, letter 'b' width: 6 pixel)
    uiRenderer->addWidget(text);

    AssertHelper::assertUnsignedIntEquals(text->getCutTextLines().size(), 2);
    AssertHelper::assertTrue(StringUtil::readUtf8String(text->getCutTextLines()[0].text) == "aaa");
    AssertHelper::assertTrue(text->getCutTextLines()[0].cutType == TextCutType::MIDDLE_WORD);
    AssertHelper::assertTrue(StringUtil::readUtf8String(text->getCutTextLines()[1].text) == "bbb");
    AssertHelper::assertTrue(text->getCutTextLines()[1].cutType == TextCutType::CLASSIC);

    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(0), 0); //first char
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(2), 2); //third char
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(3, WordCutIndexPositioning::BEGIN_OF_NEXT_LINE), 4); //first char of second line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(3, WordCutIndexPositioning::END_OF_LINE), 3); //last char of first line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(6, WordCutIndexPositioning::BEGIN_OF_NEXT_LINE), 7); //last char
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToCutTextIndex(6, WordCutIndexPositioning::END_OF_LINE), 7); //last char

    AssertHelper::assertUnsignedIntEquals(text->cutTextIndexToBaseTextIndex(0), 0); //first char
    AssertHelper::assertUnsignedIntEquals(text->cutTextIndexToBaseTextIndex(3), 3); //first char of second line (cut text index 3 is identical to cut text index 4)
    AssertHelper::assertUnsignedIntEquals(text->cutTextIndexToBaseTextIndex(4), 3); //first char of second line (cut text index 4 is identical to cut text index 3)
    AssertHelper::assertUnsignedIntEquals(text->cutTextIndexToBaseTextIndex(7), 6); //last char

    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(2), 3); //second char of first line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(3, WordCutIndexPositioning::BEGIN_OF_NEXT_LINE), 6); //first char of second line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(3, WordCutIndexPositioning::END_OF_LINE), 3); //last char of first line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(4), 6); //second char of second line
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(6), 6); //last char of second line
}

void TextTest::emptyLineAndCut() {
    auto uiRenderer = setupUiRenderer();
    auto text = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", "\naaabbb");
    text->setMaxWidth(20.0f, PIXEL); //cut after 'aaa' (letter 'a' width: 5 pixel, letter 'b' width: 6 pixel)
    uiRenderer->addWidget(text);

    AssertHelper::assertUnsignedIntEquals(text->getCutTextLines().size(), 3);
    AssertHelper::assertUnsignedIntEquals(text->getCutTextLines()[0].text.size(), 0);
    AssertHelper::assertTrue(StringUtil::readUtf8String(text->getCutTextLines()[1].text) == "aaa");
    AssertHelper::assertTrue(StringUtil::readUtf8String(text->getCutTextLines()[2].text) == "bbb");

    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(0), 0);
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(1), 4);
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(4, WordCutIndexPositioning::BEGIN_OF_NEXT_LINE), 7);
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(4, WordCutIndexPositioning::END_OF_LINE), 4);
    AssertHelper::assertUnsignedIntEquals(text->baseTextIndexToEndOfLineIndex(5), 7);
}

std::unique_ptr<UIRenderer> TextTest::setupUiRenderer() {
    renderTarget = std::make_unique<OffscreenRender>("test", true, RenderTarget::NO_DEPTH_ATTACHMENT);
    renderTarget->setOutputSize(1920, 1080, 1, false);
    i18nService = std::make_unique<I18nService>();
    UISkinService::instance().setSkin("ui/skinDefinition.uda");

    return std::make_unique<UIRenderer>(1.0f, *renderTarget, *i18nService);
}

void TextTest::centerAlignment() {
    auto uiRenderer = setupUiRenderer();
    auto text = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "testCenter", "m\nmmm");
    uiRenderer->addWidget(text);

    std::vector<Point2<float>> vertexCoord;
    text->retrieveVertexCoordinates(vertexCoord);
    float letterWidth = (float)text->getFont().getOrLoadGlyph(U'm').letterWidth;
    float firstLineStartX = vertexCoord[0].X; //first vertex of 'm' on the first line
    float secondLineStartX = vertexCoord[6].X; //first vertex of the first 'm' on the second line
    AssertHelper::assertFloatEquals(firstLineStartX - secondLineStartX, letterWidth);
    AssertHelper::assertFloatEquals(text->getWidth(), 3.0f * letterWidth);
}

void TextTest::fontTextureReplaced() {
    auto uiRenderer = setupUiRenderer();
    auto text = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", "a");
    uiRenderer->addWidget(text);
    unsigned int renderingOrder = 0;
    uiRenderer->prepareRendering(0, 0.016f, renderingOrder);
    std::shared_ptr<Texture> initialTexture = text->getTexture();

    std::vector<char32_t> newCharacters;
    for (char32_t character = 0xA1; character <= 0xFF; ++character) {
        newCharacters.push_back(character);
    }
    for (char32_t character = 0xE01; character <= 0xE3A; ++character) {
        newCharacters.push_back(character);
    }
    auto otherText = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", StringUtil::readUtf8String(newCharacters));
    uiRenderer->addWidget(otherText);

    uiRenderer->prepareRendering(0, 0.016f, renderingOrder);
    AssertHelper::assertTrue(otherText->getTexture() != initialTexture, "Font texture must be replaced by a bigger one");
    AssertHelper::assertTrue(text->getTexture() == otherText->getTexture());

    std::vector<Point2<float>> textureCoord;
    text->retrieveTextureCoordinates(textureCoord);
    const Glyph& glyph = text->getFont().getOrLoadGlyph(U'a');
    AssertHelper::assertFloatEquals(textureCoord[0].X * (float)text->getTexture()->getWidth(), (float)glyph.texturePosition.X, 0.01f);
    AssertHelper::assertFloatEquals(textureCoord[0].Y * (float)text->getTexture()->getHeight(), (float)glyph.texturePosition.Y, 0.01f);
}

void TextTest::fontTextureUpdatedOnceByRendering() {
    auto uiRenderer = setupUiRenderer();
    std::vector<std::shared_ptr<Text>> texts;
    for (std::size_t i = 0; i < 4; ++i) {
        texts.push_back(Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", "a"));
        uiRenderer->addWidget(texts.back());
    }
    unsigned int renderingOrder = 0;
    uiRenderer->prepareRendering(0, 0.016f, renderingOrder);
    std::shared_ptr<Texture> initialTexture = texts[0]->getTexture();

    char32_t newCharacter = 0xA1;
    for (const auto& text : texts) { //each text requires new glyphs
        std::vector<char32_t> newCharacters;
        for (std::size_t i = 0; i < 40; ++i) {
            newCharacters.push_back(newCharacter++);
        }
        text->updateText(StringUtil::readUtf8String(newCharacters));
        AssertHelper::assertTrue(text->getTexture() == initialTexture, "Font texture must not be updated before the rendering");
    }

    uiRenderer->prepareRendering(0, 0.016f, renderingOrder);
    AssertHelper::assertTrue(texts[0]->getTexture() != initialTexture, "Font texture must be replaced by a bigger one");
    for (const auto& text : texts) {
        AssertHelper::assertTrue(text->getTexture() == texts[0]->getTexture());
    }
}

void TextTest::fontByLanguage() {
    auto uiRenderer = setupUiRenderer();
    auto text = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "testLanguage", "认"); //not translatable text
    uiRenderer->addWidget(text);
    const Font* defaultFont = &text->getFont();
    AssertHelper::assertTrue(text->getWidth() != (float)defaultFont->getFontSize()); //character missing in the default font

    i18nService->changeLanguage("zh-CN");
    AssertHelper::assertTrue(&text->getFont() != defaultFont);
    unsigned int renderingOrder = 0;
    uiRenderer->prepareRendering(0, 0.016f, renderingOrder);
    AssertHelper::assertTrue(text->getTexture() == text->getFont().getTexture());
    AssertHelper::assertFloatEquals(text->getWidth(), (float)text->getFont().getFontSize()); //Chinese characters are as wide as the font size

    text->updateText("认认");
    AssertHelper::assertFloatEquals(text->getWidth(), 2.0f * (float)text->getFont().getFontSize());

    i18nService->changeLanguage("fr"); //language without specific font
    AssertHelper::assertTrue(text->getFont().getOrLoadGlyph(U'认').letterWidth != (int)text->getFont().getFontSize());
}

void TextTest::singleLineHeight() {
    auto uiRenderer = setupUiRenderer();
    for (const std::string line : {"H", "É", "on", "gp", "...", "国", "一"}) {
        auto text = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", line);
        uiRenderer->addWidget(text);
        AssertHelper::assertFloatEquals(text->getHeight(), (float)text->getFont().getCapitalReferenceHeight());
    }

    auto emptyText = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", "");
    uiRenderer->addWidget(emptyText);
    AssertHelper::assertFloatEquals(emptyText->getHeight(), 0.0f);
}

void TextTest::multiLinesHeight() {
    auto uiRenderer = setupUiRenderer();
    auto text = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", "H\nH");
    uiRenderer->addWidget(text);

    std::vector<Point2<float>> vertexCoord;
    text->retrieveVertexCoordinates(vertexCoord);
    AssertHelper::assertFloatEquals(vertexCoord[0].Y, 0.0f); //top of the first line
    AssertHelper::assertFloatEquals(vertexCoord[8].Y, text->getHeight()); //bottom of the second line
}

CppUnit::Test* TextTest::suite() {
    auto* suite = new CppUnit::TestSuite("TextTest");

    suite->addTest(new CppUnit::TestCaller("twoLines", &TextTest::twoLines));
    suite->addTest(new CppUnit::TestCaller("cutWord", &TextTest::cutWord));
    suite->addTest(new CppUnit::TestCaller("cutMiddleWord", &TextTest::cutMiddleWord));
    suite->addTest(new CppUnit::TestCaller("emptyLineAndCut", &TextTest::emptyLineAndCut));
    suite->addTest(new CppUnit::TestCaller("centerAlignment", &TextTest::centerAlignment));
    suite->addTest(new CppUnit::TestCaller("fontTextureReplaced", &TextTest::fontTextureReplaced));
    suite->addTest(new CppUnit::TestCaller("fontTextureUpdatedOnceByRendering", &TextTest::fontTextureUpdatedOnceByRendering));
    suite->addTest(new CppUnit::TestCaller("fontByLanguage", &TextTest::fontByLanguage));
    suite->addTest(new CppUnit::TestCaller("singleLineHeight", &TextTest::singleLineHeight));
    suite->addTest(new CppUnit::TestCaller("multiLinesHeight", &TextTest::multiLinesHeight));

    return suite;
}