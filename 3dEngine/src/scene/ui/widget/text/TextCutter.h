#pragma once

#include <functional>
#include <span>
#include <vector>

namespace urchin {

    enum class TextCutType {
        CLASSIC, //text is cut because of '\n' presence or because it is the last line
        WORD, //text is too long and is cut between two words (the space at the cut position is removed)
        MIDDLE_WORD //text is too long and is cut between two letters without removing any letter: middle of a word or between two CJK (Chinese, Japanese) characters
    };

    struct TextLine {
        std::vector<char32_t> text;
        TextCutType cutType; //reason of line is cut at the end
    };

    class TextCutter {
        public:
            using LetterWidthFunction = std::function<unsigned int(char32_t)>;

            static std::vector<TextLine> cutText(std::span<const char32_t>, int, const LetterWidthFunction&);

        private:
            static TextLine buildLine(std::span<const char32_t>, std::size_t, std::size_t, TextCutType);

            static bool isCutAllowedBetween(char32_t, char32_t);
            static bool isWrittenWithoutSpace(char32_t);
            static bool isForbiddenAtLineStart(char32_t);
            static bool isForbiddenAtLineEnd(char32_t);
    };

}
