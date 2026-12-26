#include <cmath>
#include <memory>
#include <utility>

#include "scene/ui/widget/text/Text.h"
#include "scene/ui/widget/container/Container.h"
#include "scene/ui/widget/Size.h"
#include "scene/ui/UISkinService.h"
#include "resources//ResourceRetriever.h"

namespace urchin {

    Text::Text(Position position, std::string skinName, std::string inputText, std::vector<std::string> inputTextParameters) :
            Widget(std::move(position), Size(0, 0, PIXEL)),
            skinName(std::move(skinName)),
            inputText(std::move(inputText), std::move(inputTextParameters)),
            maxWidth(-1.0f),
            maxWidthType(PIXEL),
            font(nullptr),
            alignment(TextAlignment::LEFT) {

    }

    std::shared_ptr<Text> Text::create(Widget* parent, Position position, std::string skinName, std::string inputText) {
        return Widget::create<Text>(new Text(std::move(position), std::move(skinName), std::move(inputText), {}), parent);
    }

    std::shared_ptr<Text> Text::create(Widget* parent, Position position, std::string skinName, const ParameterizedText& parameterizedText) {
        return Widget::create<Text>(new Text(std::move(position), std::move(skinName), parameterizedText.getText(), parameterizedText.getParameters()), parent);
    }

    Text::~Text() {
        if (isInitialized()) { //two cases of not initialized: the text has not been added to an UIRenderer or the UIRenderer has been removed before the text
            if (inputText.hasTranslatableText()) {
                getI18nService().remove(this);
            }
        }
    }

    void Text::createOrUpdateWidget() {
        refreshFont();
        refreshAlignment();

        if (inputText.hasTranslatableText()) {
            getI18nService().add(this);
        } else {
            baseText = inputText.translate(std::nullopt);
            refreshTextAndWidgetSize();
        }
    }

    bool Text::requireRenderer() const {
        return true;
    }

    void Text::uninitialize() {
        assert(isInitialized());
        if (inputText.hasTranslatableText()) {
            getI18nService().remove(this);
        }
        Widget::uninitialize();
    }

    void Text::prepareWidgetRendering(float) {
        if (getTexture() != font->getTexture()) { //font texture has been replaced by a bigger one because of new glyphs loaded by other texts
            changeTexture(font->getTexture());
            notifyObservers(this, TEX_COORDINATES_UPDATED);
        }
    }

    WidgetType Text::getWidgetType() const {
        return WidgetType::TEXT;
    }

    void Text::updateSize(Size) {
        throw std::runtime_error("Update size is not allowed on text: " + inputText.getText());
    }

    void Text::setMaxWidth(float maxWidth, LengthType maxWidthType) {
        this->maxWidth = maxWidth;
        this->maxWidthType = maxWidthType;

        if (isInitialized()) {
            refreshTextAndWidgetSize();
        }
    }

    int Text::getMaxWidthPixel() const {
        if (maxWidthType == PIXEL) {
            return MathFunction::roundToInt(maxWidth);
        } else if (maxWidthType == SCREEN_PERCENT) {
            return MathFunction::roundToInt(maxWidth / 100.0f * (float)getSceneSize().X);
        } else if (maxWidthType == CONTAINER_PERCENT) {
            if (!getParentContainer()) {
                throw std::runtime_error("Missing parent container on the text widget: " + baseText);
            }
            return MathFunction::roundToInt(maxWidth / 100.0f * getParentContainer()->getWidth());
        } else if (maxWidthType == PARENT_PERCENT) {
            if (!getParent()) {
                throw std::runtime_error("Missing parent on the text widget: " + baseText);
            }
            return MathFunction::roundToInt(maxWidth / 100.0f * getParent()->getWidth());
        }
        throw std::runtime_error("Unknown max width type: " + std::to_string(maxWidthType));
    }

    void Text::updateText(std::string inputText) {
        updateText(ParameterizedText(std::move(inputText), {}));
    }

    void Text::updateText(ParameterizedText parameterizedText) {
        if (inputText.hasTranslatableText()) {
            getI18nService().remove(this);
        }

        inputText = std::move(parameterizedText);

        if (!inputText.hasTranslatableText()) {
            baseText = inputText.translate(std::nullopt);
            refreshTextAndWidgetSize();
        } else {
            getI18nService().add(this);
        }
    }

    const ParameterizedText& Text::getInputText() const {
        return inputText;
    }

    /**
     * @return input text translated for i18n text
     */
    const std::string& Text::getBaseText() const {
        return baseText;
    }

    /**
     * @return base text cut in line
     */
    const std::vector<TextLine>& Text::getCutTextLines() const {
        return cutTextLines;
    }

    std::size_t Text::cutTextIndexToBaseTextIndex(std::size_t cutTextIndex) const {
        int delta = 0;
        std::size_t currentIndex = 0;
        for (const TextLine& lineIndex : cutTextLines) {
            for (std::size_t columnIndex = 0; columnIndex <= lineIndex.text.size(); ++columnIndex) {
                if (currentIndex == cutTextIndex) {
                    return (std::size_t)((long)cutTextIndex + delta);
                } else {
                    currentIndex++;
                }
            }
            if (lineIndex.cutType == TextCutType::MIDDLE_WORD) {
                delta--;
            }
        }
        throw std::runtime_error("Cut text lines index " + std::to_string(cutTextIndex) + " does not exist for text: " + baseText);
    }

    std::size_t Text::baseTextIndexToCutTextIndex(std::size_t baseTextIndex, WordCutIndexPositioning wordCutIndexPositioning) const {
        std::size_t cutTextDelta = 0;
        std::size_t currentCutTextIndex = 0;
        for (const TextLine& lineIndex : cutTextLines) {
            for (std::size_t columnIndex = 0; columnIndex <= lineIndex.text.size(); ++columnIndex) {
                if (currentCutTextIndex == baseTextIndex + cutTextDelta) {
                    if (columnIndex == lineIndex.text.size() && lineIndex.cutType == TextCutType::MIDDLE_WORD && wordCutIndexPositioning == WordCutIndexPositioning::BEGIN_OF_NEXT_LINE) {
                        //index cannot be at end of line when cut type is middle of word
                        return currentCutTextIndex + 1;
                    }
                    return currentCutTextIndex;
                } else if (columnIndex == lineIndex.text.size() && lineIndex.cutType == TextCutType::MIDDLE_WORD) {
                    currentCutTextIndex++;
                    cutTextDelta++;
                } else {
                    currentCutTextIndex++;
                }
            }
        }
        throw std::runtime_error("Base text index " + std::to_string(baseTextIndex) + " does not exist for text: " + baseText);
    }

    std::size_t Text::baseTextIndexToEndOfLineIndex(std::size_t baseTextIndex, WordCutIndexPositioning wordCutIndexPositioning) const {
        std::size_t cutTextIndex = baseTextIndexToCutTextIndex(baseTextIndex, wordCutIndexPositioning);

        std::size_t currentIndex = 0;
        for (const TextLine& textLine : cutTextLines) {
            if (currentIndex + textLine.text.size() >= cutTextIndex) {
                std::size_t textEndOfCurrentLineIndex = currentIndex + textLine.text.size();
                std::size_t endOfLineDelta = textEndOfCurrentLineIndex - cutTextIndex;
                return baseTextIndex + endOfLineDelta;
            }

            currentIndex += textLine.text.size() + 1 /* for line return */;
        }
        throw std::runtime_error("Base text index " + std::to_string(baseTextIndex) + " does not exist for text: " + baseText);
    }

    void Text::refreshTranslation(const LanguageTranslator& languageTranslator) {
        baseText = inputText.translate(std::make_optional(languageTranslator));
        refreshTextAndWidgetSize();
    }

    const Font& Text::getFont() const {
        return *font;
    }

     void Text::retrieveVertexCoordinates(std::vector<Point2<float>>& vertexCoord) {
        assert(vertexCoord.empty());
        vertexCoord.reserve(baseText.size() * 6);

        float textWidth = 0.0f;
        for (const TextLine& textLine : cutTextLines) {
            textWidth = std::max(textWidth, computeLineWidth(textLine));
        }

        float offsetY = 0.0f;
        for (const TextLine& textLine : cutTextLines) { //each line
            float offsetX = 0.0f;
            if (alignment == TextAlignment::CENTER) {
                offsetX = std::round((textWidth - computeLineWidth(textLine)) / 2.0f);
            } else if (alignment == TextAlignment::RIGHT) {
                offsetX = textWidth - computeLineWidth(textLine);
            }
            for (char32_t textLetter : textLine.text) { //each letter
                auto letterShiftX = (float)font->getOrLoadGlyph(textLetter).shiftX;
                auto letterShiftY = (float)font->getOrLoadGlyph(textLetter).shiftY;
                auto letterWidth = (float)font->getOrLoadGlyph(textLetter).bitmapWidth;
                auto letterHeight = (float)font->getOrLoadGlyph(textLetter).bitmapHeight;
                auto letterOffsetX = offsetX + letterShiftX;
                auto letterOffsetY = offsetY - letterShiftY;

                vertexCoord.emplace_back(letterOffsetX, letterOffsetY);
                vertexCoord.emplace_back(letterWidth + letterOffsetX, letterOffsetY);
                vertexCoord.emplace_back(letterWidth + letterOffsetX, letterHeight + letterOffsetY);

                vertexCoord.emplace_back(letterOffsetX, letterOffsetY);
                vertexCoord.emplace_back(letterWidth + letterOffsetX, letterHeight + letterOffsetY);
                vertexCoord.emplace_back(letterOffsetX, letterHeight + letterOffsetY);

                offsetX += (float)font->getOrLoadGlyph(textLetter).letterWidth;
            }
            offsetY += (float)font->getSpaceBetweenLines();
        }

        if (vertexCoord.empty()) {
            vertexCoord.emplace_back(0.0f ,0.0f);
            vertexCoord.emplace_back(0.0f ,0.0f);
            vertexCoord.emplace_back(0.0f ,0.0f);
        }
    }

     void Text::retrieveTextureCoordinates(std::vector<Point2<float>>& textureCoord) {
        assert(textureCoord.empty());
        textureCoord.reserve(baseText.size() * 6);

        auto textureWidth = (float)getTexture()->getWidth();
        auto textureHeight = (float)getTexture()->getHeight();

        for (const TextLine& textLine : cutTextLines) { //each line
            for (char32_t textLetter : textLine.text) { //each letter
                const Glyph& glyph = font->getOrLoadGlyph(textLetter);
                float sMin = (float)glyph.texturePosition.X / textureWidth;
                float tMin = (float)glyph.texturePosition.Y / textureHeight;
                float sMax = (float)(glyph.texturePosition.X + (int)glyph.bitmapWidth) / textureWidth;
                float tMax = (float)(glyph.texturePosition.Y + (int)glyph.bitmapHeight) / textureHeight;

                textureCoord.emplace_back(sMin, tMin);
                textureCoord.emplace_back(sMax, tMin);
                textureCoord.emplace_back(sMax, tMax);

                textureCoord.emplace_back(sMin, tMin);
                textureCoord.emplace_back(sMax, tMax);
                textureCoord.emplace_back(sMin, tMax);
            }
        }

        if (textureCoord.empty()) {
            textureCoord.emplace_back(0.0f ,0.0f);
            textureCoord.emplace_back(0.0f ,0.0f);
            textureCoord.emplace_back(0.0f ,0.0f);
        }
    }

    void Text::refreshTextAndWidgetSize() {
        //cut the text if needed
        cutText();

        //compute widget size
        float width = 0.0f;
        float height = 0.0f;
        for (const auto& textLine : cutTextLines) { //each line
            for (char32_t textLetter : textLine.text) { //each letter
                auto letterHeight = (float)font->getOrLoadGlyph(textLetter).letterHeight;
                height = std::max(height, letterHeight);
            }
            width = std::max(width, computeLineWidth(textLine));
        }

        //new glyphs could have been loaded
        if (getTexture() != font->getTexture()) {
            changeTexture(font->getTexture());
        }

        std::size_t numberOfInterLines = cutTextLines.empty() ? 0 : cutTextLines.size() - 1;
        if (numberOfInterLines > 0) {
            height = (float)(font->getHeight() + (numberOfInterLines * font->getSpaceBetweenLines()));
        }
        Widget::updateSize(Size(width, height, PIXEL));
    }

    void Text::cutText() {
        std::vector<char32_t> u32Text;
        StringUtil::readCodepoints(baseText, u32Text);

        cutTextLines = TextCutter::cutText(u32Text, getMaxWidthPixel(), [this](char32_t textLetter) {
            return (unsigned int)std::max(font->getOrLoadGlyph(textLetter).letterWidth, 0);
        });
    }

    void Text::refreshFont() {
        auto textChunk = UISkinService::instance().getSkinReader().getFirstChunk(true, "text", UdaAttribute("skin", skinName));
        std::string ttfFilename = UISkinService::instance().getSkinReader().getFirstChunk(true, "font", UdaAttribute(), textChunk)->getStringValue();
        std::string fontColor = UISkinService::instance().getSkinReader().getFirstChunk(true, "color", UdaAttribute(), textChunk)->getStringValue();
        unsigned int fontHeight = retrieveFontHeight(textChunk);

        std::map<std::string, std::string, std::less<>> fontParams = {
            {"fontSize", std::to_string(fontHeight)},
            {"fontColor", fontColor},
            {"useMipmap", "1"}
        };
        font = ResourceRetriever::instance().getResource<Font>(ttfFilename, fontParams);
        changeTexture(font->getTexture());
    }

    void Text::refreshAlignment() {
        auto textChunk = UISkinService::instance().getSkinReader().getFirstChunk(true, "text", UdaAttribute("skin", skinName));
        auto alignmentChunk = UISkinService::instance().getSkinReader().getFirstChunk(false, "alignment", UdaAttribute(), textChunk);
        if (!alignmentChunk || alignmentChunk->getStringValue() == "left") {
            alignment = TextAlignment::LEFT;
        } else if (alignmentChunk->getStringValue() == "center") {
            alignment = TextAlignment::CENTER;
        } else if (alignmentChunk->getStringValue() == "right") {
            alignment = TextAlignment::RIGHT;
        } else {
            throw std::runtime_error("Unknown text alignment '" + alignmentChunk->getStringValue() + "' for skin: " + skinName);
        }
    }

    float Text::computeLineWidth(const TextLine& textLine) const {
        float lineWidth = 0.0f;
        for (char32_t textLetter : textLine.text) {
            lineWidth += (float)font->getOrLoadGlyph(textLetter).letterWidth;
        }
        return lineWidth;
    }

    unsigned int Text::retrieveFontHeight(const UdaChunk* textChunk) const {
        Length fontHeight = UISkinService::instance().loadLength(textChunk, "height");
        if (fontHeight.type == PIXEL) {
            return MathFunction::roundToUInt(fontHeight.value);
        } else if (fontHeight.type == SCREEN_PERCENT) {
            return MathFunction::roundToUInt(fontHeight.value / 100.0f * (float)getSceneSize().Y);
        }
        throw std::runtime_error("Unimplemented length type for font height: " + std::to_string(fontHeight.type));
    }

}
