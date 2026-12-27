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
    AssertHelper::assertTrue(otherText->getTexture() != initialTexture, "Font texture must be replaced by a bigger one");

    unsigned int renderingOrder = 0;
    uiRenderer->prepareRendering(0, 0.016f, renderingOrder);
    AssertHelper::assertTrue(text->getTexture() == otherText->getTexture());

    std::vector<Point2<float>> textureCoord;
    text->retrieveTextureCoordinates(textureCoord);
    const Glyph& glyph = text->getFont().getOrLoadGlyph(U'a');
    AssertHelper::assertFloatEquals(textureCoord[0].X * (float)text->getTexture()->getWidth(), (float)glyph.texturePosition.X, 0.01f);
    AssertHelper::assertFloatEquals(textureCoord[0].Y * (float)text->getTexture()->getHeight(), (float)glyph.texturePosition.Y, 0.01f);
}

void TextTest::fallbackFont() {
    auto uiRenderer = setupUiRenderer();
    auto text = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", "a认");
    uiRenderer->addWidget(text);

    const Font& font = text->getFont();
    int missingCharacterWidth = font.getOrLoadGlyph(0xE000).letterWidth; //character missing in both fonts
    int fallbackCharacterWidth = font.getOrLoadGlyph(U'认').letterWidth; //character existing only in the fallback font
    AssertHelper::assertIntEquals(fallbackCharacterWidth, (int)font.getFontSize()); //Chinese characters are as wide as the font size
    AssertHelper::assertTrue(fallbackCharacterWidth != missingCharacterWidth);
    AssertHelper::assertFloatEquals(text->getWidth(), (float)(font.getOrLoadGlyph(U'a').letterWidth + fallbackCharacterWidth));
}

//TODO review next 4 tests
void TextTest::fallbackFontVerticalCenter() {
    auto uiRenderer = setupUiRenderer();
    auto latinText = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", "H");
    uiRenderer->addWidget(latinText);
    auto chineseText = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", "国");
    uiRenderer->addWidget(chineseText);

    std::vector<Point2<float>> vertexCoord;
    chineseText->retrieveVertexCoordinates(vertexCoord);
    float glyphCenterY = (vertexCoord[0].Y + vertexCoord[2].Y) / 2.0f; //top left and bottom right vertices
    AssertHelper::assertFloatEquals(chineseText->getHeight(), latinText->getHeight());
    AssertHelper::assertFloatEquals(glyphCenterY, chineseText->getHeight() / 2.0f, 0.51f); //glyph position is rounded to the pixel
}

void TextTest::mainFontWithCjkCharacters() {
    std::string fontFilename = FileSystem::instance().getResourcesDirectory() + "ui/fonts/fallbackFont.otf"; //font containing 'H' and some CJK characters
    Font font(fontFilename, "", 40, Vector3(1.0f, 1.0f, 1.0f), false);

    for (char32_t character : {U'国', U'认', U'一' /* flat character */, U'한'}) {
        const Glyph& glyph = font.getOrLoadGlyph(character);
        float glyphCenterY = (float)glyph.bitmapHeight / 2.0f - (float)glyph.shiftY;
        AssertHelper::assertFloatEquals(glyphCenterY, (float)font.getCapitalReferenceHeight() / 2.0f, 2.0f); //glyph position is defined by the font
    }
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
    for (const std::string line : {"H", "国"}) {
        auto text = Text::create(nullptr, Position(0.0f, 0.0f, PIXEL), "test", line + "\n" + line);
        uiRenderer->addWidget(text);

        std::vector<Point2<float>> vertexCoord;
        text->retrieveVertexCoordinates(vertexCoord);
        float glyphsCenterY = (vertexCoord[0].Y + vertexCoord[8].Y) / 2.0f; //top of the first line and bottom of the second line
        AssertHelper::assertFloatEquals(glyphsCenterY, text->getHeight() / 2.0f, 0.51f); //glyph position is rounded to the pixel
    }
}

CppUnit::Test* TextTest::suite() {
    auto* suite = new CppUnit::TestSuite("TextTest");

    suite->addTest(new CppUnit::TestCaller("twoLines", &TextTest::twoLines));
    suite->addTest(new CppUnit::TestCaller("cutWord", &TextTest::cutWord));
    suite->addTest(new CppUnit::TestCaller("cutMiddleWord", &TextTest::cutMiddleWord));
    suite->addTest(new CppUnit::TestCaller("emptyLineAndCut", &TextTest::emptyLineAndCut));
    suite->addTest(new CppUnit::TestCaller("centerAlignment", &TextTest::centerAlignment));
    suite->addTest(new CppUnit::TestCaller("fontTextureReplaced", &TextTest::fontTextureReplaced));
    suite->addTest(new CppUnit::TestCaller("fallbackFont", &TextTest::fallbackFont));
    suite->addTest(new CppUnit::TestCaller("fallbackFontVerticalCenter", &TextTest::fallbackFontVerticalCenter));
    suite->addTest(new CppUnit::TestCaller("mainFontWithCjkCharacters", &TextTest::mainFontWithCjkCharacters));
    suite->addTest(new CppUnit::TestCaller("singleLineHeight", &TextTest::singleLineHeight));
    suite->addTest(new CppUnit::TestCaller("multiLinesHeight", &TextTest::multiLinesHeight));

    return suite;
}