#include <optional>
#include <string_view>

#include "scene/ui/widget/text/TextCutter.h"
#include "resources/font/UnicodeUtil.h"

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
     * @return True when the text can be cut between the two letters although there is no space: Chinese and Japanese texts have no space between the words
     */
    bool TextCutter::isCutAllowedBetween(char32_t previousLetter, char32_t letter) {
        if (!isWrittenWithoutSpace(previousLetter) && !isWrittenWithoutSpace(letter)) {
            return false;
        } else if (previousLetter == U' ') {
            return false; //cut on the space instead
        }
        return !isForbiddenAtLineEnd(previousLetter) && !isForbiddenAtLineStart(letter);
    }

    bool TextCutter::isWrittenWithoutSpace(char32_t letter) {
        //Korean characters are excluded because Korean words are separated by spaces
        return UnicodeUtil::isCjkCharacter(letter) && !UnicodeUtil::isKoreanCharacter(letter);
    }

    bool TextCutter::isForbiddenAtLineStart(char32_t letter) {
        static constexpr std::u32string_view FORBIDDEN_LETTERS =
                U"!%),.:;?]}" //ASCII
                U"\u00B7\u2019\u201D\u2014\u2026" //· ’ ” — …
                U"\u3000\u3001\u3002\u3005\u3009\u300B\u300D\u300F\u3011\u3015\u3017" //ideographic space 、 。 々 〉 》 」 』 】 〕 〗
                U"\u3041\u3043\u3045\u3047\u3049\u3063\u3083\u3085\u3087\u308E\u3095\u3096" //small Hiragana: ぁ ぃ ぅ ぇ ぉ っ ゃ ゅ ょ ゎ ゕ ゖ
                U"\u30A1\u30A3\u30A5\u30A7\u30A9\u30C3\u30E3\u30E5\u30E7\u30EE\u30F5\u30F6" //small Katakana: ァ ィ ゥ ェ ォ ッ ャ ュ ョ ヮ ヵ ヶ
                U"\u301C\u309D\u309E\u30FB\u30FC\u30FD\u30FE" //Japanese marks: 〜 ゝ ゞ ・ ー ヽ ヾ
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
