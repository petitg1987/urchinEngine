#include <UrchinCommon.h>

#include "loader/font/LoaderTTF.h"

namespace urchin {

    std::shared_ptr<Font> LoaderTTF::loadFromFile(const std::string& ttfFilename, const std::map<std::string, std::string, std::less<>>& params) {
        assert(params.contains("fontSize"));
        assert(params.contains("fontColor"));
        assert(params.contains("useMipmap"));
        unsigned int fontSize = TypeConverter::toUnsignedInt(params.find("fontSize")->second);
        Vector3<float> fontColor = TypeConverter::toVector3(params.find("fontColor")->second);
        bool useMipmap = TypeConverter::toBool(params.find("useMipmap")->second);

        return std::make_shared<Font>(ttfFilename, fontSize, fontColor, useMipmap);
    }

}
