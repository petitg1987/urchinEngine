#pragma once

#include <string>
#include <vector>
#include <cppunit/TestFixture.h>
#include <cppunit/Test.h>
#include <Urchin3dEngine.h>

class TextCutterTest final : public CppUnit::TestFixture {
    public:
        static CppUnit::Test* suite();

        void latinWords();
        void latinLongWord();
        void remainingWordTooLong();
        void chineseWithoutSpace();
        void chineseWithSpace();
        void chineseCutOnSpace();
        void chineseWithLatinWord();
        void koreanWords();
        void japaneseSmallKanaNotAtLineStart();
        void japaneseLongVowelNotAtLineStart();
        void punctuationNotAtLineStart();
        void punctuationNotAtLineEnd();
        void consecutivePunctuations();
        void onlyPunctuations();
        void lineReturns();

    private:
        void assertCutText(const std::string&, int, const std::vector<std::string>&, urchin::TextCutType) const;
};
