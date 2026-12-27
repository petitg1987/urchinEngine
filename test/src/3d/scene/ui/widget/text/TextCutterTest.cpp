#include <cppunit/TestSuite.h>
#include <cppunit/TestCaller.h>

#include "3d/scene/ui/widget/text/TextCutterTest.h"
#include "AssertHelper.h"
using namespace urchin;

void TextCutterTest::latinWords() {
    assertCutText("aaa bbb ccc", 35, {"aaa bbb", "ccc"}, TextCutType::WORD);
}

void TextCutterTest::latinLongWord() {
    assertCutText("aa bbbbbb", 20, {"aa", "bbbb", "bb"}, TextCutType::WORD);
}

void TextCutterTest::remainingWordTooLong() {
    assertCutText("a bbbW", 20, {"a", "bbb", "W"}, TextCutType::WORD);
}

void TextCutterTest::chineseWithoutSpace() {
    assertCutText("观察房间找出变化", 30, {"观察房", "间找出", "变化"}, TextCutType::MIDDLE_WORD);
}

void TextCutterTest::chineseWithSpace() {
    assertCutText("按 E 打开房间的门", 50, {"按 E 打开", "房间的门"}, TextCutType::MIDDLE_WORD);
}

void TextCutterTest::chineseCutOnSpace() {
    assertCutText("观察 房间", 30, {"观察", "房间"}, TextCutType::WORD);
}

void TextCutterTest::chineseWithLatinWord() {
    assertCutText("观察Room房间", 35, {"观察", "Room房", "间"}, TextCutType::MIDDLE_WORD);
}

void TextCutterTest::koreanWords() {
    assertCutText("방을 확인", 40, {"방을", "확인"}, TextCutType::WORD);
}

void TextCutterTest::japaneseSmallKanaNotAtLineStart() {
    assertCutText("報告チャレ", 30, {"報告", "チャレ"}, TextCutType::MIDDLE_WORD);
    assertCutText("物が変わった", 40, {"物が変", "わった"}, TextCutType::MIDDLE_WORD);
}

void TextCutterTest::japaneseLongVowelNotAtLineStart() {
    assertCutText("探すルール", 30, {"探す", "ルール"}, TextCutType::MIDDLE_WORD);
}

void TextCutterTest::punctuationNotAtLineStart() {
    assertCutText("观察房，间找", 30, {"观察", "房，间", "找"}, TextCutType::MIDDLE_WORD);
}

void TextCutterTest::punctuationNotAtLineEnd() {
    assertCutText("观察（房间）", 30, {"观察", "（房", "间）"}, TextCutType::MIDDLE_WORD);
}

void TextCutterTest::consecutivePunctuations() {
    assertCutText("观察房间。”找", 40, {"观察房", "间。”找"}, TextCutType::MIDDLE_WORD);
}

void TextCutterTest::onlyPunctuations() {
    assertCutText("。。。。", 20, {"。。", "。。"}, TextCutType::MIDDLE_WORD);
}

void TextCutterTest::lineReturns() {
    assertCutText("观察\n\n房间", 0, {"观察", "", "房间"}, TextCutType::CLASSIC);
}

void TextCutterTest::assertCutText(const std::string& text, int maxWidth, const std::vector<std::string>& expectedLines, TextCutType expectedFirstCutType) const {
    std::vector<char32_t> u32Text;
    StringUtil::readCodepoints(text, u32Text);

    std::vector<TextLine> textLines = TextCutter::cutText(u32Text, maxWidth, [](char32_t letter) {
        bool isAsciiNotW = letter < 0x80 && letter != U'W';
        return isAsciiNotW ? 5u : 10u;
    });

    AssertHelper::assertUnsignedIntEquals(textLines.size(), expectedLines.size());
    for (std::size_t i = 0; i < textLines.size(); ++i) {
        AssertHelper::assertStringEquals(StringUtil::readUtf8String(textLines[i].text), expectedLines[i]);
    }
    AssertHelper::assertTrue(textLines.front().cutType == expectedFirstCutType);
    AssertHelper::assertTrue(textLines.back().cutType == TextCutType::CLASSIC);
}

CppUnit::Test* TextCutterTest::suite() {
    auto* suite = new CppUnit::TestSuite("TextCutterTest");

    suite->addTest(new CppUnit::TestCaller("latinWords", &TextCutterTest::latinWords));
    suite->addTest(new CppUnit::TestCaller("latinLongWord", &TextCutterTest::latinLongWord));
    suite->addTest(new CppUnit::TestCaller("remainingWordTooLong", &TextCutterTest::remainingWordTooLong));
    suite->addTest(new CppUnit::TestCaller("chineseWithoutSpace", &TextCutterTest::chineseWithoutSpace));
    suite->addTest(new CppUnit::TestCaller("chineseWithSpace", &TextCutterTest::chineseWithSpace));
    suite->addTest(new CppUnit::TestCaller("chineseCutOnSpace", &TextCutterTest::chineseCutOnSpace));
    suite->addTest(new CppUnit::TestCaller("chineseWithLatinWord", &TextCutterTest::chineseWithLatinWord));
    suite->addTest(new CppUnit::TestCaller("koreanWords", &TextCutterTest::koreanWords));
    suite->addTest(new CppUnit::TestCaller("japaneseSmallKanaNotAtLineStart", &TextCutterTest::japaneseSmallKanaNotAtLineStart));
    suite->addTest(new CppUnit::TestCaller("japaneseLongVowelNotAtLineStart", &TextCutterTest::japaneseLongVowelNotAtLineStart));
    suite->addTest(new CppUnit::TestCaller("punctuationNotAtLineStart", &TextCutterTest::punctuationNotAtLineStart));
    suite->addTest(new CppUnit::TestCaller("punctuationNotAtLineEnd", &TextCutterTest::punctuationNotAtLineEnd));
    suite->addTest(new CppUnit::TestCaller("consecutivePunctuations", &TextCutterTest::consecutivePunctuations));
    suite->addTest(new CppUnit::TestCaller("onlyPunctuations", &TextCutterTest::onlyPunctuations));
    suite->addTest(new CppUnit::TestCaller("lineReturns", &TextCutterTest::lineReturns));

    return suite;
}
