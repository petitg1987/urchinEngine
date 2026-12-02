#include <fstream>
#include <stdexcept>

#include "loader/model/ModelTextReader.h"

namespace urchin {

    ModelTextReader::ModelTextReader(std::string filename) :
            filename(std::move(filename)) {
        std::ifstream file(this->filename, std::ios::in | std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            throw std::invalid_argument("Unable to open file: " + this->filename);
        }
        content.resize((std::size_t)file.tellg());
        file.seekg(0);
        file.read(content.data(), (std::streamsize)content.size());
        remainingContent = content;
    }

    /**
     * Return the next non-empty line without the line ending characters.
     */
    std::string_view ModelTextReader::nextLine() {
        const char* contentEnd = remainingContent.data() + remainingContent.size();
        const char* lineBegin = remainingContent.data();
        const char* lineEnd = lineBegin;
        while (true) {
            while (lineEnd != contentEnd && *lineEnd != '\n') {
                ++lineEnd;
            }
            const char* nextLineBegin = (lineEnd == contentEnd) ? contentEnd : lineEnd + 1;
            if (lineEnd != lineBegin && *(lineEnd - 1) == '\r') {
                --lineEnd;
            }
            if (lineEnd != lineBegin || nextLineBegin == contentEnd) {
                remainingContent = std::string_view(nextLineBegin, (std::size_t)(contentEnd - nextLineBegin));
                return {lineBegin, (std::size_t)(lineEnd - lineBegin)};
            }
            lineBegin = nextLineBegin; //skip empty line
            lineEnd = lineBegin;
        }
    }

    std::string_view ModelTextReader::nextToken(std::string_view& line) const {
        const char* lineEnd = line.data() + line.size();
        const char* tokenBegin = line.data();
        while (tokenBegin != lineEnd && (*tokenBegin == ' ' || *tokenBegin == '\t')) {
            ++tokenBegin;
        }
        const char* tokenEnd = tokenBegin;
        while (tokenEnd != lineEnd && *tokenEnd != ' ' && *tokenEnd != '\t') {
            ++tokenEnd;
        }
        line = std::string_view(tokenEnd, (std::size_t)(lineEnd - tokenEnd));
        return {tokenBegin, (std::size_t)(tokenEnd - tokenBegin)};
    }

    /**
     * Return the next token without its surrounding quotes
     */
    std::string ModelTextReader::nextQuotedString(std::string_view& line) const {
        std::string_view token = nextToken(line);
        if (token.size() >= 2) {
            token = token.substr(1, token.size() - 2);
        }
        return std::string(token);
    }

}
