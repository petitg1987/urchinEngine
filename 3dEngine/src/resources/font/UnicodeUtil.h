#pragma once

namespace urchin {

    class UnicodeUtil {
        public:
            static bool isCharacterDisplayable(char32_t);
            static bool isCjkCharacter(char32_t);
            static bool isKoreanCharacter(char32_t);
    };

}
