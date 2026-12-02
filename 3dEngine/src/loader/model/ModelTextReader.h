#pragma once

#include <charconv>
#include <stdexcept>
#include <string>
#include <string_view>

namespace urchin {

    class ModelTextReader {
        public:
            explicit ModelTextReader(std::string);
            ModelTextReader(const ModelTextReader&) = delete;
            ModelTextReader& operator=(const ModelTextReader&) = delete;

            std::string_view nextLine();
            std::string_view nextToken(std::string_view&) const;
            template<class T> T nextNumber(std::string_view&) const;
            template<class T> T nextNumberAcrossLines(std::string_view&);
            std::string nextQuotedString(std::string_view&) const;

        private:
            template<class T> T toNumber(std::string_view) const;

            std::string filename;
            std::string content;
            std::string_view remainingContent;
    };

    #include "ModelTextReader.inl"

}
