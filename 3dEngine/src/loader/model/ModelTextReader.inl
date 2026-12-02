template<class T> T ModelTextReader::nextNumber(std::string_view& line) const {
    return toNumber<T>(nextToken(line));
}

template<class T> T ModelTextReader::nextNumberAcrossLines(std::string_view& line) {
    std::string_view token = nextToken(line);
    while (token.empty() && !remainingContent.empty()) {
        line = nextLine();
        token = nextToken(line);
    }
    return toNumber<T>(token);
}

template<class T> T ModelTextReader::toNumber(std::string_view token) const {
    T value{};
    auto [endPtr, errorCode] = std::from_chars(token.data(), token.data() + token.size(), value);
    if (errorCode != std::errc() || endPtr != token.data() + token.size()) {
        throw std::invalid_argument("Invalid number '" + std::string(token) + "' in file: " + filename);
    }
    return value;
}
