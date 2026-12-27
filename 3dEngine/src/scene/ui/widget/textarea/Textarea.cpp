#include "scene/ui/widget/textarea/Textarea.h"
#include "resources/font/UnicodeUtil.h"
#include "scene/ui/widget/TextFieldConst.h"

namespace urchin {

    Textarea::Textarea(Position position, Size size, std::string skinName) :
            Widget(std::move(position), size),
            skinName(std::move(skinName)),
            maxCharacter(-1),
            scrollbarWidthInPixel(0.0f),
            cursorIndex(0),
            cursorBlink(0.0f),
            selectModeOn(false),
            selectionStartIndex(0),
            ctrlLeftKeyPressed(false),
            ctrlRightKeyPressed(false),
            state(INACTIVE) {

    }

    std::shared_ptr<Textarea> Textarea::create(Widget* parent, Position position, Size size, std::string skinName) {
        return Widget::create<Textarea>(new Textarea(std::move(position), size, std::move(skinName)), parent);
    }

    void Textarea::uninitialize() {
        hideVirtualKeyboard();
        Widget::uninitialize();
    }

    WidgetType Textarea::getWidgetType() const {
        return WidgetType::TEXTAREA;
    }

    std::string Textarea::getText() const {
        return text->getBaseText();
    }

    const Text& Textarea::getTextWidget() const {
        return *text;
    }

    void Textarea::updateText(const std::string& text) {
        StringUtil::readCodepoints(text, this->originalText);
        refreshText(true);

        this->cursorIndex = originalText.size();
        refreshCursorPosition(this->cursorIndex);
        resetSelection();
    }

    void Textarea::setAllowedCharacters(const std::string& allowedCharacters) {
        StringUtil::readCodepoints(allowedCharacters, this->allowedCharacters);
    }

    void Textarea::setMaxCharacter(unsigned int maxCharacter) {
        this->maxCharacter = (int)maxCharacter;
    }

    unsigned int Textarea::getMaxCharacter() const {
        return (unsigned int)maxCharacter;
    }

    unsigned int Textarea::getCharacterCount() const {
        return (unsigned int)originalText.size();
    }

    void Textarea::createOrUpdateWidget() {
        //delete children
        detachChild(textContainer.get());

        //skin information
        auto textareaChunk = UISkinService::instance().getSkinReader().getFirstChunk(true, "textarea", UdaAttribute("skin", skinName));

        auto skinChunkDefault = UISkinService::instance().getSkinReader().getFirstChunk(true, "skin", UdaAttribute("type", "default"), textareaChunk);
        texTextareaDefault = UISkinService::instance().createWidgetTexture((unsigned int)getWidth(), (unsigned int)getHeight(), skinChunkDefault, &getPadding());
        changeTexture(texTextareaDefault);

        auto skinChunkFocus = UISkinService::instance().getSkinReader().getFirstChunk(false, "skin", UdaAttribute("type", "focus"), textareaChunk);
        if (skinChunkFocus) {
            texTextareaFocus = UISkinService::instance().createWidgetTexture((unsigned int) getWidth(), (unsigned int) getHeight(), skinChunkFocus);
        } else {
            texTextareaFocus = texTextareaDefault;
        }

        auto scrollbarSkinChunk = UISkinService::instance().getSkinReader().getFirstChunk(true, "scrollbarSkin", UdaAttribute(), textareaChunk);
        std::string scrollbarSkinName = scrollbarSkinChunk->getStringValue();
        auto scrollbarChunk = UISkinService::instance().getSkinReader().getFirstChunk(true, "scrollbar", UdaAttribute("skin", scrollbarSkinName));
        Length scrollbarWidth = UISkinService::instance().loadLength(scrollbarChunk, "width");
        scrollbarWidthInPixel = widthLengthToPixel(scrollbarWidth.value, scrollbarWidth.type, [] {return 0.0f;}) + TextFieldConst::TEXT_AND_SCROLLBAR_SHIFT;
        textContainer = Container::createScrollable(this, Position(0.0f, 0.0f, SCREEN_PERCENT, PARENT_CONTENT_LEFT_TOP), Size(100.0f, 100.0f, PARENT_PERCENT), scrollbarSkinName);

        auto textSkinChunk = UISkinService::instance().getSkinReader().getFirstChunk(true, "textSkin", UdaAttribute(), textareaChunk);
        text = Text::create(textContainer.get(), Position(0.0f, 0.0f, PIXEL), textSkinChunk->getStringValue(), "");
        float maxWidthText = getWidth() - (float)(getPadding().leftPixel + getPadding().rightPixel) - scrollbarWidthInPixel;
        text->setMaxWidth(maxWidthText, PIXEL);
        text->updatePosition(Position(0.0f, (float)text->getFont().getLineMargin(), PIXEL)); //without margin, the accents of the first line would be cut by the container
        textZone = Container::create(textContainer.get(), Position(0.0f, 0.0f, PIXEL), Size(1.0f, 1.0f, PIXEL));

        Vector3<float> fontColor = text->getFont().getFontColor();
        std::vector<unsigned char> cursorColor = {static_cast<unsigned char>(fontColor.X * 255), static_cast<unsigned char>(fontColor.Y * 255), static_cast<unsigned char>(fontColor.Z * 255), 255};
        texCursorAlbedo = Texture::build("cursor albedo", 1, 1, TextureFormat::RGBA_8_UINT_NORM, cursorColor.data(), TransparencyData::buildOpaque(), TextureDataType::INT_8);
        Size cursorSize(TextFieldConst::CURSOR_WIDTH_PIXEL, (float)(text->getFont().getCapitalReferenceHeight() + text->getFont().getLineMargin() * 2), PIXEL);
        cursor = StaticBitmap::create(textContainer.get(), Position(0.0f, 0.0f, PIXEL), cursorSize, texCursorAlbedo);
        cursor->setIsVisible(false);

        Vector4<float> selectionColor = UISkinService::instance().getSkinReader().getFirstChunk(true, "selectionColor", UdaAttribute(), textareaChunk)->getVector4Value();
        TransparencyData transparencyData = TransparencyData::buildFromAlpha(selectionColor.W, selectionColor.W);
        selectionTexture = Texture::build("textSelection", 1, 1, TextureFormat::RGBA_32_FLOAT, &selectionColor, transparencyData, TextureDataType::FLOAT_32);

        refreshText(false);
        refreshCursorPosition(cursorIndex);
    }

    bool Textarea::requireRenderer() const {
        return true;
    }

    bool Textarea::onKeyPressEvent(InputKey key) {
        if (key == InputKey::CTRL_LEFT) {
            ctrlLeftKeyPressed = true;
        } else if (key == InputKey::CTRL_RIGHT) {
            ctrlRightKeyPressed = true;
        } else if (isClickKey(key)) {
            if (widgetRectangle().collideWithPoint(Point2(getMouseX(), getMouseY()))) {
                state = ACTIVE;
                changeTexture(texTextareaFocus);
                showVirtualKeyboard(VirtualKeyboardType::MULTIPLE_LINES);

                Rectangle2D textZone(
                        Point2(getGlobalPositionX(), getGlobalPositionY()),
                        Point2(getGlobalPositionX() + (int)getWidth() - (int)scrollbarWidthInPixel, getGlobalPositionY() + (int)getHeight()));
                if (textZone.collideWithPoint(Point2(getMouseX(), getMouseY()))) {
                    int localMouseX = getMouseX() - text->getGlobalPositionX();
                    int localMouseY = getMouseY() - text->getGlobalPositionY();
                    cursorIndex = computeCursorIndex(localMouseX, localMouseY);
                    refreshCursorPosition(cursorIndex);
                    resetSelection();
                    selectModeOn = true;
                }
                return false;
            } else {
                state = INACTIVE;
                changeTexture(texTextareaDefault);
                cursor->setIsVisible(false);
                resetSelection();
                hideVirtualKeyboard();
            }
        } else if (state == ACTIVE) {
            std::size_t previousCursorIndex = cursorIndex;
            bool hadTextSelection = hasTextSelected();

            if (key == InputKey::A) {
                if (isCtrlKeyPressed()) {
                    selectionStartIndex = 0;
                    cursorIndex = originalText.size();
                    refreshCursorPosition(cursorIndex);
                    displaySelection();
                    return false;
                }
            } else if (key == InputKey::C) {
                if (isCtrlKeyPressed() && hasTextSelected()) {
                    std::span<char32_t> selectedText = std::span(originalText).subspan(
                        std::min(selectionStartIndex, cursorIndex),
                        std::max(selectionStartIndex, cursorIndex) - std::min(selectionStartIndex, cursorIndex));
                    getClipboard().setText(StringUtil::readUtf8String(selectedText));
                    return false;
                }
            } else if (key == InputKey::X) {
                if (isCtrlKeyPressed() && hasTextSelected()) {
                    std::span<char32_t> selectedText = std::span(originalText).subspan(
                            std::min(selectionStartIndex, cursorIndex),
                            std::max(selectionStartIndex, cursorIndex) - std::min(selectionStartIndex, cursorIndex));
                    getClipboard().setText(StringUtil::readUtf8String(selectedText));
                    deleteSelectedText();
                    return false;
                }
            } else if (key == InputKey::V) {
                if (isCtrlKeyPressed() && !getClipboard().getText().empty()) {
                    deleteSelectedText();
                    std::string textToPaste = getClipboard().getText();
                    const char* textIt = &textToPaste[0];
                    const char* textEndIt = textIt + textToPaste.size();
                    while (textIt != textEndIt) {
                        onCharEvent(StringUtil::readNextCodepoint(textIt, textEndIt));
                    }
                    return false;
                }
            } else if (InputKeyNavigation::isLeft(key)) {
                if (hasTextSelected()) {
                    cursorIndex = std::min(cursorIndex, selectionStartIndex);
                    refreshCursorPosition(cursorIndex);
                    resetSelection();
                    return false;
                } else if (cursorIndex > 0) {
                    cursorIndex--;
                    refreshCursorPosition(cursorIndex);
                    resetSelection();
                    return false;
                }
            } else if (InputKeyNavigation::isRight(key)) {
                if (hasTextSelected()) {
                    cursorIndex = std::max(cursorIndex, selectionStartIndex);
                    refreshCursorPosition(cursorIndex);
                    resetSelection();
                    return false;
                } else if (cursorIndex < originalText.size()) {
                    cursorIndex++;
                    refreshCursorPosition(cursorIndex);
                    resetSelection();
                    return false;
                }
            } else if (InputKeyNavigation::isUp(key)) {
                cursorIndex = computeCursorIndex(cursorPosition.X, cursorPosition.Y - (int)text->getFont().getSpaceBetweenLines());
                refreshCursorPosition(cursorIndex);
                resetSelection();
                return previousCursorIndex == cursorIndex && !hadTextSelection;
            } else if (InputKeyNavigation::isDown(key)) {
                cursorIndex = computeCursorIndex(cursorPosition.X, cursorPosition.Y + (int)text->getFont().getSpaceBetweenLines());
                refreshCursorPosition(cursorIndex);
                resetSelection();
                return previousCursorIndex == cursorIndex && !hadTextSelection;
            } else if (key == InputKey::BACKSPACE) {
                if (hasTextSelected()) {
                    deleteSelectedText();
                    return false;
                } else if (cursorIndex > 0) {
                    originalText.erase(originalText.begin() + ((long)cursorIndex - 1));
                    refreshText(true);

                    cursorIndex--;
                    refreshCursorPosition(cursorIndex);
                    resetSelection();
                    return false;
                }
            } else if (key == InputKey::DEL) {
                if (hasTextSelected()) {
                    deleteSelectedText();
                    return false;
                } else if (cursorIndex < originalText.size()) {
                    originalText.erase(originalText.begin() + (long)cursorIndex);
                    refreshText(true);

                    refreshCursorPosition(cursorIndex);
                    resetSelection();
                    return false;
                }
            } else if (key == InputKey::ENTER || key == InputKey::NUM_PAD_ENTER) {
                if (hasTextSelected()) {
                    deleteSelectedText();
                }

                originalText.insert(originalText.begin() + (long)cursorIndex, U'\n');
                refreshText(true);

                cursorIndex++;
                refreshCursorPosition(cursorIndex);
                resetSelection();
                return false;
            }
        }
        return true;
    }

    bool Textarea::onKeyReleaseEvent(InputKey key) {
        if (key == InputKey::CTRL_LEFT) {
            ctrlLeftKeyPressed = false;
        } else if (key == InputKey::CTRL_RIGHT) {
            ctrlRightKeyPressed = false;
        } else if (isClickKey(key)) {
            if (selectModeOn) {
                selectModeOn = false;
                return false;
            }
        }
        return true;
    }

    bool Textarea::onCharEvent(char32_t unicodeCharacter) {
        if (state == ACTIVE) {
            if (isCharacterAllowed(unicodeCharacter)) {
                if (hasTextSelected()) {
                    deleteSelectedText();
                }

                if (!isMaxCharacterReach()) {
                    originalText.insert(originalText.begin() + (long)cursorIndex, unicodeCharacter);
                    refreshText(true);

                    cursorIndex++;
                    refreshCursorPosition(cursorIndex);
                    resetSelection();
                }
            }
            return false;
        }
        return true;
    }

    bool Textarea::onMouseMoveEvent(int mouseX, int mouseY) {
        if (selectModeOn) {
            int localMouseX = mouseX - text->getGlobalPositionX();
            int localMouseY = mouseY - text->getGlobalPositionY();

            cursorIndex = computeCursorIndex(localMouseX, localMouseY);
            refreshCursorPosition(cursorIndex);
            displaySelection();
            return false;
        }
        return true;
    }

    void Textarea::onResetStateEvent() {
        state = INACTIVE;
        changeTexture(texTextareaDefault);
        hideVirtualKeyboard();
    }

    void Textarea::onGameControllerFocusUpdate() {
        if (isGameControllerFocused()) {
            state = ACTIVE;
            changeTexture(texTextareaFocus);
            refreshCursorPosition(cursorIndex);
            showVirtualKeyboard(VirtualKeyboardType::MULTIPLE_LINES);
        } else {
            state = INACTIVE;
            changeTexture(texTextareaDefault);
            cursor->setIsVisible(false);
            resetSelection();
            hideVirtualKeyboard();
        }
    }

    bool Textarea::isCharacterAllowed(char32_t unicodeCharacter) const {
        if (!UnicodeUtil::isCharacterDisplayable(unicodeCharacter) && unicodeCharacter != '\n') {
            return false;
        }
        return allowedCharacters.empty() || std::ranges::find(allowedCharacters, unicodeCharacter) != allowedCharacters.end();
    }

    bool Textarea::isMaxCharacterReach() const {
        if (maxCharacter == -1) {
            return false;
        }
        return (int)getCharacterCount() >= maxCharacter;
    }

    void Textarea::refreshText(bool textUpdated) {
        text->updateText(StringUtil::readUtf8String(originalText));
        textZone->updateSize(Size(1.0f, text->getHeight() + 2.0f * (float)text->getFont().getLineMargin(), PIXEL));
        textContainer->notifyChildrenUpdated(); //ugly

        if (textUpdated) {
            for (auto& eventListener : getEventListeners()) {
                eventListener->onValueChange(this);
            }
        }
    }

    Point2<int> Textarea::computeCursorPosition(std::size_t cursorIdx, WordCutIndexPositioning wordCutIndexPositioning) const {
        std::size_t textCursorIndex = text->baseTextIndexToCutTextIndex(cursorIdx, wordCutIndexPositioning);
        std::size_t currentIndex = 0;

        Point2<int> computedCursorPosition;
        computedCursorPosition.Y = 0.0f;
        for (const TextLine& textLine : text->getCutTextLines()) {
            computedCursorPosition.X = 0.0f;
            for (std::size_t columnIndex = 0; columnIndex <= textLine.text.size(); ++columnIndex) {
                if (currentIndex == textCursorIndex) {
                    return computedCursorPosition;
                } else {
                    if (columnIndex < textLine.text.size()) {
                        char32_t textLetter = textLine.text[columnIndex];
                        computedCursorPosition.X += text->getFont().getOrLoadGlyph(textLetter).letterWidth;
                    }

                    currentIndex++;
                }
            }
            computedCursorPosition.Y += (int)text->getFont().getSpaceBetweenLines();
        }
        throw std::runtime_error("Cursor position not found at index " + std::to_string(textCursorIndex) + " for text: " + StringUtil::readUtf8String(originalText));
    }

    void Textarea::refreshCursorPosition(std::size_t cursorIdx) {
        cursorPosition = computeCursorPosition(cursorIdx);
        adjustScrollToCursor();
        cursorBlink = 0.0f;

        cursor->updatePosition(Position((float)cursorPosition.X, (float)cursorPosition.Y, PIXEL));
        textContainer->notifyChildrenUpdated(); //ugly
    }

    void Textarea::adjustScrollToCursor() const {
        float linePosY = (float)cursorPosition.Y + (float)textContainer->getScrollShiftY(); //top of the line, including its margin
        float lineHeight = cursor->getHeight();

        float deltaScrollShiftPixel = 0.0f;
        if (linePosY < textContainer->getPositionY()) {
            deltaScrollShiftPixel = textContainer->getPositionY() - linePosY;
        } else if (linePosY + lineHeight > (textContainer->getPositionY() + textContainer->getHeight())) {
            deltaScrollShiftPixel = (textContainer->getPositionY() + textContainer->getHeight()) - (linePosY + lineHeight);
        }

        int scrollShiftPixel = textContainer->getScrollShiftY() + MathFunction::roundToInt(deltaScrollShiftPixel);
        textContainer->updateScrollShiftY(scrollShiftPixel);
    }

    std::size_t Textarea::computeCursorIndex(int approximatePositionX, int approximatePositionY) const {
        std::size_t textCursorIndex = 0;

        float currentHeight = 0.0;
        for (std::size_t lineIndex = 0; lineIndex < text->getCutTextLines().size(); ++lineIndex) {
            if (lineIndex != 0) {
                textCursorIndex++; //move cursor from previous line end to beginning of current line
            }

            currentHeight += (float)text->getFont().getSpaceBetweenLines();
            if ((float)approximatePositionY < currentHeight) {
                float currentWidth = 0.0f;
                for (std::size_t columnIndex = 0; columnIndex < text->getCutTextLines()[lineIndex].text.size(); ++columnIndex, ++textCursorIndex) {
                    char32_t textLetter = text->getCutTextLines()[lineIndex].text[columnIndex];
                    currentWidth += (float)text->getFont().getOrLoadGlyph(textLetter).letterWidth / 2.0f;
                    if ((float)approximatePositionX < currentWidth) {
                        break;
                    }
                    currentWidth += (float)text->getFont().getOrLoadGlyph(textLetter).letterWidth / 2.0f;
                }
                break;
            } else {
                textCursorIndex += text->getCutTextLines()[lineIndex].text.size(); //index at end of line
            }
        }

        return text->cutTextIndexToBaseTextIndex(textCursorIndex);
    }

    bool Textarea::isCtrlKeyPressed() const {
        return ctrlLeftKeyPressed || ctrlRightKeyPressed;
    }

    bool Textarea::hasTextSelected() const {
        return selectionStartIndex != cursorIndex;
    }

    void Textarea::resetSelection() {
        selectionStartIndex = cursorIndex;
        resetDisplaySelection();
    }

    void Textarea::resetDisplaySelection() {
        std::ranges::for_each(selectionImages, [&](const std::shared_ptr<StaticBitmap>& selectionImg){ textContainer->detachChild(selectionImg.get()); });
        selectionImages.clear();
    }

    void Textarea::displaySelection() {
        resetDisplaySelection();

        std::size_t displaySelectionStartIndex = std::min(selectionStartIndex, cursorIndex);
        std::size_t displaySelectionEndIndex = std::max(selectionStartIndex, cursorIndex);
        std::size_t currentSelectionIndex = displaySelectionStartIndex;
        std::size_t lineIndex = 0;

        while (currentSelectionIndex < displaySelectionEndIndex) {
            std::size_t endOfCurrentLineIndex = text->baseTextIndexToEndOfLineIndex(currentSelectionIndex);
            endOfCurrentLineIndex = std::min(endOfCurrentLineIndex, displaySelectionEndIndex);

            Point2<int> displaySelectionStartPos = computeCursorPosition(currentSelectionIndex, WordCutIndexPositioning::BEGIN_OF_NEXT_LINE);
            Point2<int> displaySelectionEndPos = computeCursorPosition(endOfCurrentLineIndex, WordCutIndexPositioning::END_OF_LINE);

            Position selectionPosition((float) displaySelectionStartPos.X, (float) displaySelectionStartPos.Y, PIXEL);
            Size selectionSize((float) (displaySelectionEndPos.X - displaySelectionStartPos.X), cursor->getHeight(), PIXEL);
            std::shared_ptr<StaticBitmap> selectionImg = StaticBitmap::create(textContainer.get(), selectionPosition, selectionSize, selectionTexture);
            selectionImages.push_back(std::move(selectionImg));

            currentSelectionIndex = endOfCurrentLineIndex;
            if (text->getCutTextLines()[lineIndex].cutType != TextCutType::MIDDLE_WORD) {
                currentSelectionIndex++; //for line return
            }
            lineIndex++;
        }
    }

    void Textarea::deleteSelectedText() {
        if (selectionStartIndex != cursorIndex) {
            long startDeletionIndex = (long)std::min(selectionStartIndex, cursorIndex);
            long endDeletionIndex = (long)std::max(selectionStartIndex, cursorIndex);
            originalText.erase(originalText.begin() + startDeletionIndex, originalText.begin() + endDeletionIndex);
        }
        refreshText(true);

        cursorIndex = std::min(selectionStartIndex, cursorIndex);
        refreshCursorPosition(cursorIndex);
        resetSelection();
    }

    void Textarea::prepareWidgetRendering(float dt) {
        //cursor
        cursorBlink += dt * TextFieldConst::CURSOR_BLINK_SPEED;
        if (state == ACTIVE) {
            if (((int)cursorBlink % 2) == 0) {
                cursor->setIsVisible(true);
            } else {
                cursor->setIsVisible(false);
            }
        }
    }

}
