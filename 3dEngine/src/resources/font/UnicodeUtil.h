#pragma once

namespace urchin {

    class UnicodeUtil {
        public:
            static bool isCharacterManaged(char32_t); //unicode range 0000-007F (Basic Latin) + 0080-00FF (Latin-1 Supplement)
            static bool isCharacterDisplayable(char32_t);
    };

}
