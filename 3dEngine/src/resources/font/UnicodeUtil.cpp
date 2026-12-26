#include "resources/font/UnicodeUtil.h"

namespace urchin {

    bool UnicodeUtil::isCharacterDisplayable(char32_t unicodeCharacter) {
        return unicodeCharacter <= 0xFF //only 'Basic Latin' and 'Latin-1 Supplement' unicode //TODO to remove ?
                && unicodeCharacter > 0x1F //ignore 'Controls C0' unicode
                && (unicodeCharacter < 0x7F || unicodeCharacter > 0x9F); //ignore 'Delete' and 'Controls C1' unicode
    }

}
