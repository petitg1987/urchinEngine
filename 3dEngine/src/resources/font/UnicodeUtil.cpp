#include "resources/font/UnicodeUtil.h"

namespace urchin {

    bool UnicodeUtil::isCharacterDisplayable(char32_t unicodeCharacter) {
        return unicodeCharacter > 0x1F //ignore 'Controls C0' unicode
                && (unicodeCharacter < 0x7F || unicodeCharacter > 0x9F); //ignore 'Delete' and 'Controls C1' unicode
    }

    bool UnicodeUtil::isCjkCharacter(char32_t unicodeCharacter) {
        return isKoreanCharacter(unicodeCharacter)
                || (unicodeCharacter >= 0x2E80 && unicodeCharacter <= 0x312F) //radicals, CJK punctuation, Hiragana, Katakana, Bopomofo
                || (unicodeCharacter >= 0x3190 && unicodeCharacter <= 0x4DBF) //CJK strokes, enclosed CJK, CJK extension A
                || (unicodeCharacter >= 0x4E00 && unicodeCharacter <= 0x9FFF) //CJK unified ideographs
                || (unicodeCharacter >= 0xF900 && unicodeCharacter <= 0xFAFF) //CJK compatibility ideographs
                || (unicodeCharacter >= 0xFE30 && unicodeCharacter <= 0xFE4F) //CJK compatibility forms
                || (unicodeCharacter >= 0xFF00 && unicodeCharacter <= 0xFF9F) //full width ASCII, half width Katakana
                || (unicodeCharacter >= 0xFFE0 && unicodeCharacter <= 0xFFE6) //full width symbols
                || (unicodeCharacter >= 0x20000 && unicodeCharacter <= 0x3FFFF); //CJK extensions B and following
    }

    bool UnicodeUtil::isKoreanCharacter(char32_t unicodeCharacter) {
        return (unicodeCharacter >= 0x1100 && unicodeCharacter <= 0x11FF) //Hangul Jamo
                || (unicodeCharacter >= 0x3130 && unicodeCharacter <= 0x318F) //Hangul compatibility Jamo
                || (unicodeCharacter >= 0xA960 && unicodeCharacter <= 0xA97F) //Hangul Jamo extended A
                || (unicodeCharacter >= 0xAC00 && unicodeCharacter <= 0xD7FF) //Hangul syllables, Hangul Jamo extended B
                || (unicodeCharacter >= 0xFFA0 && unicodeCharacter <= 0xFFDC); //half width Hangul
    }

}
