#include <optional>
#include <string_view>

#include "scene/ui/widget/text/TextCutter.h"

namespace urchin {

    std::vector<TextLine> TextCutter::cutText(std::span<const char32_t> text, int maxWidth, const LetterWidthFunction& letterWidthFunction) {
        struct CutPosition {
            std::size_t index;
            TextCutType cutType;
        };

        std::vector<TextLine> textLines;
        std::size_t startLineIndex = 0;
        unsigned int lineWidth = 0;
        std::optional<CutPosition> lastCutPosition; //last position in the current line where the text can be properly cut

        for (std::size_t letterIndex = 0; letterIndex < text.size(); ++letterIndex) {
            char32_t letter = text[letterIndex];

            if (letter == U'\n') {
                textLines.push_back(buildLine(text, startLineIndex, letterIndex, TextCutType::CLASSIC));
                startLineIndex = letterIndex + 1;
                lineWidth = 0;
                lastCutPosition.reset();
                continue;
            } else if (maxWidth <= 0) {
                continue;
            }

            if (letterIndex > startLineIndex) {
                if (letter == U' ') {
                    lastCutPosition = CutPosition{.index = letterIndex, .cutType = TextCutType::WORD};
                } else if (isCutAllowedBetween(text[letterIndex - 1], letter)) {
                    lastCutPosition = CutPosition{.index = letterIndex, .cutType = TextCutType::MIDDLE_WORD};
                }
            }

            lineWidth += letterWidthFunction(letter);
            while (lineWidth > (unsigned int)maxWidth && letterIndex > startLineIndex) { //cut too long line
                CutPosition cutPosition = lastCutPosition.value_or(CutPosition{.index = letterIndex, .cutType = TextCutType::MIDDLE_WORD});
                textLines.push_back(buildLine(text, startLineIndex, cutPosition.index, cutPosition.cutType));
                startLineIndex = cutPosition.cutType == TextCutType::WORD ? cutPosition.index + 1 : cutPosition.index;
                lastCutPosition.reset();

                lineWidth = 0;
                for (std::size_t i = startLineIndex; i <= letterIndex; ++i) {
                    lineWidth += letterWidthFunction(text[i]);
                }
            }
        }

        textLines.push_back(buildLine(text, startLineIndex, text.size(), TextCutType::CLASSIC));
        return textLines;
    }

    TextLine TextCutter::buildLine(std::span<const char32_t> text, std::size_t startIndex, std::size_t endIndex, TextCutType cutType) {
        std::span<const char32_t> line = text.subspan(startIndex, endIndex - startIndex);
        return TextLine{.text = std::vector(line.begin(), line.end()), .cutType = cutType};
    }

    /**
     * @return True when the text can be cut between the two letters although there is no space: CJK texts have no space between the words
     */
    bool TextCutter::isCutAllowedBetween(char32_t previousLetter, char32_t letter) {
        if (!isCjkCharacter(previousLetter) && !isCjkCharacter(letter)) {
            return false;
        } else if (previousLetter == U' ') {
            return false; //cut on the space instead
        }
        return !isForbiddenAtLineEnd(previousLetter) && !isForbiddenAtLineStart(letter);
    }

    bool TextCutter::isCjkCharacter(char32_t letter) {
        //Korean characters are excluded because Korean words are separated by spaces
        return (letter >= 0x2E80 && letter <= 0x312F) //radicals, CJK punctuation, Hiragana, Katakana, Bopomofo
                || (letter >= 0x3190 && letter <= 0x4DBF) //CJK strokes, enclosed CJK, CJK extension A
                || (letter >= 0x4E00 && letter <= 0x9FFF) //CJK unified ideographs
                || (letter >= 0xF900 && letter <= 0xFAFF) //CJK compatibility ideographs
                || (letter >= 0xFE30 && letter <= 0xFE4F) //CJK compatibility forms
                || (letter >= 0xFF00 && letter <= 0xFF9F) //full width ASCII, half width Katakana
                || (letter >= 0xFFE0 && letter <= 0xFFE6) //full width symbols
                || (letter >= 0x20000 && letter <= 0x3FFFF); //CJK extensions B and following
    }

    bool TextCutter::isForbiddenAtLineStart(char32_t letter) {
        static constexpr std::u32string_view FORBIDDEN_LETTERS =
                U"!%),.:;?]}" //ASCII
                U"\u00B7\u2019\u201D\u2014\u2026" //· ’ ” — …
                U"\u3000\u3001\u3002\u3005\u3009\u300B\u300D\u300F\u3011\u3015\u3017" //ideographic space 、 。 々 〉 》 」 』 】 〕 〗
                U"\uFF01\uFF05\uFF09\uFF0C\uFF0E\uFF1A\uFF1B\uFF1F\uFF3D\uFF5D\uFF5E"; //！ ％ ） ， ． ： ； ？ ］ ｝ ～
        return FORBIDDEN_LETTERS.contains(letter);
    }

    bool TextCutter::isForbiddenAtLineEnd(char32_t letter) {
        static constexpr std::u32string_view FORBIDDEN_LETTERS =
                U"([{" //ASCII
                U"\u2018\u201C" //‘ “
                U"\u3008\u300A\u300C\u300E\u3010\u3014\u3016" //〈 《 「 『 【 〔 〖
                U"\uFF08\uFF3B\uFF5B"; //（ ［ ｛
        return FORBIDDEN_LETTERS.contains(letter);
    }

}
