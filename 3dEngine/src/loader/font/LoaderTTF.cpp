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

        std::string fallbackFilename;
        if (ConfigService::instance().isExist("ui.fallbackFont") && !ConfigService::instance().getStringValue("ui.fallbackFont").empty()) {
            fallbackFilename = FileSystem::instance().getResourcesDirectory() + ConfigService::instance().getStringValue("ui.fallbackFont");
        }

        return std::make_shared<Font>(ttfFilename, fallbackFilename, fontSize, fontColor, useMipmap);
    }

}
