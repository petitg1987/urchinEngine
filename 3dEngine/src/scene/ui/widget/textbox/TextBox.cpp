#include <utility>
#include <UrchinCommon.h>

#include "scene/ui/widget/textbox/TextBox.h"
#include "resources/font/UnicodeUtil.h"
#include "scene/ui/widget/TextFieldConst.h"

namespace urchin {

    TextBox::TextBox(Position position, Size size, std::string skinName) :
            Widget(std::move(position), size),
            skinName(std::move(skinName)),
            maxCharacter(-1),
            text(nullptr),
            maxWidthText(0),
            startTextIndex(0),
            cursorIndex(0),
            cursorBlink(0.0f),
            selectModeOn(false),
            selectionStartIndex(0),
            ctrlLeftKeyPressed(false),
            ctrlRightKeyPressed(false),
            state(INACTIVE) {

    }

    std::shared_ptr<TextBox> TextBox::create(Widget* parent, Position position, Size size, std::string skinName) {
        return Widget::create<TextBox>(new TextBox(std::move(position), size, std::move(skinName)), parent);
    }

    void TextBox::createOrUpdateWidget() {
        //detach children
        detachChild(cursor.get());
        detachChild(text.get());

        //skin information
        auto textBoxChunk = UISkinService::instance().getSkinReader().getFirstChunk(true, "textBox", UdaAttribute("skin", skinName));

        auto skinChunkDefault = UISkinService::instance().getSkinReader().getFirstChunk(true, "skin", UdaAttribute("type", "default"), textBoxChunk);
        texTextBoxDefault = UISkinService::instance().createWidgetTexture((unsigned int)getWidth(), (unsigned int)getHeight(), skinChunkDefault, &getPadding());
        changeTexture(texTextBoxDefault);

        auto skinChunkFocus = UISkinService::instance().getSkinReader().getFirstChunk(false, "skin", UdaAttribute("type", "focus"), textBoxChunk);
        if (skinChunkFocus) {
            texTextBoxFocus = UISkinService::instance().createWidgetTexture((unsigned int) getWidth(), (unsigned int) getHeight(), skinChunkFocus);
        } else {
            texTextBoxFocus = texTextBoxDefault;
        }

        auto textSkinChunk = UISkinService::instance().getSkinReader().getFirstChunk(true, "textSkin", UdaAttribute(), textBoxChunk);
        text = Text::create(this, Position(0.0f, 0.0f, PIXEL, PARENT_CONTENT_LEFT_CENTERY, LEFT_CENTERY), textSkinChunk->getStringValue(), "");
        maxWidthText = (unsigned int)((int)getWidth() - ((int)getPadding().leftPixel + (int)getPadding().rightPixel + (int)TextFieldConst::CURSOR_WIDTH_PIXEL));

        Vector3<float> fontColor = text->getFont().getFontColor();
        std::vector<unsigned char> cursorColor = {static_cast<unsigned char>(fontColor.X * 255), static_cast<unsigned char>(fontColor.Y * 255), static_cast<unsigned char>(fontColor.Z * 255), 255};
        texCursorAlbedo = Texture::build("cursor albedo", 1, 1, TextureFormat::RGBA_8_UINT_NORM, cursorColor.data(), TransparencyData::buildOpaque(), TextureDataType::INT_8);
        Size cursorSize(TextFieldConst::CURSOR_WIDTH_PIXEL, (float)text->getFont().getMaxCapitalHeight() + ((float)TextFieldConst::CURSOR_HEIGHT_MARGIN_PIXEL * 2.0f), PIXEL);
        cursor = StaticBitmap::create(this, Position(0.0f, 0.0f, PIXEL), cursorSize, texCursorAlbedo);
        cursor->setIsVisible(false);

        Vector4<float> selectionColor = UISkinService::instance().getSkinReader().getFirstChunk(true, "selectionColor", UdaAttribute(), textBoxChunk)->getVector4Value();
        TransparencyData transparencyData = TransparencyData::buildFromAlpha(selectionColor.W, selectionColor.W);
        std::shared_ptr<Texture> selectionTexture = Texture::build("textSelection", 1, 1, TextureFormat::RGBA_32_FLOAT, &selectionColor, transparencyData, TextureDataType::FLOAT_32);
        selectionImage = StaticBitmap::create(this, Position(0.0f, 0.0f, PIXEL), Size(0.0f, 0.0f, PIXEL), selectionTexture);
        selectionImage->setIsVisible(false);

        refreshText(false);
        refreshCursorPosition(cursorIndex);
    }

    bool TextBox::requireRenderer() const {
        return true;
    }

    void TextBox::uninitialize() {
        hideVirtualKeyboard();
        Widget::uninitialize();
    }

    WidgetType TextBox::getWidgetType() const {
        return WidgetType::TEXTBOX;
    }

    std::string TextBox::getText() const {
        return StringUtil::readUtf8String(originalText);
    }

    const Text& TextBox::getTextWidget() const {
        return *text;
    }

    void TextBox::updateText(const std::string& text) {
        StringUtil::readCodepoints(text, this->originalText);
        cursorIndex = originalText.size();
        refreshText(true);
        resetSelection();
    }

    void TextBox::setAllowedCharacters(const std::string& allowedCharacters) {
        StringUtil::readCodepoints(allowedCharacters, this->allowedCharacters);
    }

    void TextBox::setMaxCharacter(unsigned int maxCharacter) {
        this->maxCharacter = (int)maxCharacter;
    }

    unsigned int TextBox::getMaxCharacter() const {
        return (unsigned int)maxCharacter;
    }

    unsigned int TextBox::getCharacterCount() const {
        return (unsigned int)originalText.size();
    }

    bool TextBox::onKeyPressEvent(InputKey key) {
        if (key == InputKey::CTRL_LEFT) {
            ctrlLeftKeyPressed = true;
        } else if (key == InputKey::CTRL_RIGHT) {
            ctrlRightKeyPressed = true;
        } else if (isClickKey(key)) {
            if (widgetRectangle().collideWithPoint(Point2(getMouseX(), getMouseY()))) {
                state = ACTIVE;
                changeTexture(texTextBoxFocus);
                showVirtualKeyboard(VirtualKeyboardType::SINGLE_LINE);

                int localMouseX = getMouseX() - text->getGlobalPositionX();
                int localMouseY = getMouseY() - text->getGlobalPositionY();
                cursorIndex = computeCursorIndex(localMouseX, localMouseY);
                refreshCursorPosition(cursorIndex);
                resetSelection();
                selectModeOn = true;
                return false;
            } else {
                state = INACTIVE;
                changeTexture(texTextBoxDefault);
                cursor->setIsVisible(false);
                resetSelection();
                hideVirtualKeyboard();
            }
        } else if (state == ACTIVE) {
            if (key == InputKey::A) {
                if (isCtrlKeyPressed()) {
                    selectionStartIndex = 0;
                    cursorIndex = originalText.size();
                    refreshCursorPosition(cursorIndex);
                    refreshText(false);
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
                    refreshText(false);
                    resetSelection();
                    return false;
                } else if (cursorIndex > 0) {
                    cursorIndex--;
                    refreshText(false);
                    resetSelection();
                    return false;
                }
            } else if (InputKeyNavigation::isRight(key)) {
                if (hasTextSelected()) {
                    cursorIndex = std::max(cursorIndex, selectionStartIndex);
                    refreshText(false);
                    resetSelection();
                    return false;
                } else if (cursorIndex < originalText.size()) {
                    cursorIndex++;
                    refreshText(false);
                    resetSelection();
                    return false;
                }
            } else if (key == InputKey::BACKSPACE) {
                if (hasTextSelected()) {
                    deleteSelectedText();
                    return false;
                } else if (cursorIndex > 0) {
                    originalText.erase(originalText.begin() + ((long)cursorIndex - 1));

                    cursorIndex--;
                    refreshText(true);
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
                    resetSelection();
                    return false;
                }
            }
        }
        return true;
    }

    bool TextBox::onKeyReleaseEvent(InputKey key) {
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

    bool TextBox::onCharEvent(char32_t unicodeCharacter) {
        if (state == ACTIVE) {
            if (isCharacterAllowed(unicodeCharacter)) {
                if (hasTextSelected()) {
                    deleteSelectedText();
                }

                if (!isMaxCharacterReach()) {
                    originalText.insert(originalText.begin() + (long)cursorIndex, unicodeCharacter);

                    cursorIndex++;
                    refreshText(true);

                    resetSelection();
                }
            }
            return false;
        }
        return true;
    }

    bool TextBox::onMouseMoveEvent(int mouseX, int mouseY) {
        if (selectModeOn) {
            int localMouseX = mouseX - text->getGlobalPositionX();
            int localMouseY = mouseY - text->getGlobalPositionY();

            cursorIndex = computeCursorIndex(localMouseX, localMouseY);
            refreshCursorPosition(cursorIndex);
            refreshText(false);
            displaySelection();
            return false;
        }
        return true;
    }

    void TextBox::onResetStateEvent() {
        state = INACTIVE;
        changeTexture(texTextBoxDefault);
        hideVirtualKeyboard();
    }

    void TextBox::onGameControllerFocusUpdate() {
        if (isGameControllerFocused()) {
            state = ACTIVE;
            changeTexture(texTextBoxFocus);
            refreshCursorPosition(cursorIndex);
            showVirtualKeyboard(VirtualKeyboardType::SINGLE_LINE);
        } else {
            state = INACTIVE;
            changeTexture(texTextBoxDefault);
            cursor->setIsVisible(false);
            resetSelection();
            hideVirtualKeyboard();
        }
    }

    bool TextBox::isCharacterAllowed(char32_t unicodeCharacter) const {
        if (!UnicodeUtil::isCharacterDisplayable(unicodeCharacter)) {
            return false;
        }
        return allowedCharacters.empty() || std::ranges::find(allowedCharacters, unicodeCharacter) != allowedCharacters.end();
    }

    bool TextBox::isMaxCharacterReach() const {
        return maxCharacter != -1 && (int)getCharacterCount() >= maxCharacter;
    }

    void TextBox::refreshText(bool textUpdated) {
        refreshCursorPosition(cursorIndex);

        if (cursorPosition.X > (int)maxWidthText) {
            std::size_t endTextIndex = (std::size_t)std::max((int)cursorIndex - 1, 0);

            unsigned int widthText = 0;
            for (startTextIndex = endTextIndex; true; --startTextIndex) {
                char32_t textLetter = originalText[startTextIndex];
                widthText += (unsigned int)std::max(text->getFont().getOrLoadGlyph(textLetter).letterWidth, 0);
                if (widthText > maxWidthText) {
                    startTextIndex++;
                    break;
                } else if (startTextIndex == 0) {
                    break;
                }
            }
        } else if (cursorIndex <= startTextIndex) {
            startTextIndex = (std::size_t)std::max((int)cursorIndex - 1, 0);
        }

        unsigned int widthText = 0;
        std::size_t endTextIndex;
        for (endTextIndex = startTextIndex; endTextIndex < originalText.size(); ++endTextIndex) {
            char32_t textLetter = originalText[endTextIndex];
            widthText += (unsigned int)std::max(text->getFont().getOrLoadGlyph(textLetter).letterWidth, 0);
            if (widthText > maxWidthText) {
                break;
            }
        }

        std::span<char32_t> textToDisplay = std::span(originalText).subspan(startTextIndex, endTextIndex - startTextIndex);
        text->updateText(StringUtil::readUtf8String(textToDisplay));

        refreshCursorPosition(cursorIndex);

        //event
        if (textUpdated) {
            for (auto& eventListener : getEventListeners()) {
                eventListener->onValueChange(this);
            }
        }
    }

    Point2<int> TextBox::computeCursorPosition(std::size_t cursorIdx) const {
        Point2<int> computedCursorPosition(0.0f, 0.0f);
        for (std::size_t i = startTextIndex; i < cursorIdx; ++i) {
            char32_t textLetter = originalText[i];
            computedCursorPosition.X += text->getFont().getOrLoadGlyph(textLetter).letterWidth;
        }
        return computedCursorPosition;
    }

    void TextBox::refreshCursorPosition(std::size_t cursorIdx) {
        cursorPosition = computeCursorPosition(cursorIdx);
        cursorBlink = 0.0f;

        cursor->updatePosition(Position((float)cursorPosition.X, (float)cursorPosition.Y, PIXEL, PARENT_LEFT_CENTERY, LEFT_CENTERY));
    }

    std::size_t TextBox::computeCursorIndex(int approximatePositionX, int) const {
        const auto& font = text->getFont();
        float widthText = 0.0f;

        std::size_t computedCursorIndex = startTextIndex;
        for (; computedCursorIndex < originalText.size(); ++computedCursorIndex) {
            char32_t textLetter = originalText[computedCursorIndex];
            widthText += (float)font.getOrLoadGlyph(textLetter).letterWidth / 2.0f;
            if (widthText > (float)approximatePositionX) {
                break;
            }
            widthText += (float)font.getOrLoadGlyph(textLetter).letterWidth / 2.0f;
        }
        return computedCursorIndex;
    }

    bool TextBox::isCtrlKeyPressed() const {
        return ctrlLeftKeyPressed || ctrlRightKeyPressed;
    }

    bool TextBox::hasTextSelected() const {
        return selectionStartIndex != cursorIndex;
    }

    void TextBox::resetSelection() {
        selectionStartIndex = cursorIndex;
        selectionImage->setIsVisible(false);
    }

    void TextBox::displaySelection() const {
        selectionImage->setIsVisible(true);

        std::size_t displaySelectionStartIndex = std::min(selectionStartIndex, cursorIndex);
        std::size_t displaySelectionEndIndex = std::max(selectionStartIndex, cursorIndex);

        Point2<int> displaySelectionStartPos = computeCursorPosition(displaySelectionStartIndex) + Point2(0, -(int)TextFieldConst::CURSOR_HEIGHT_MARGIN_PIXEL);
        Point2<int> displaySelectionEndPos = computeCursorPosition(displaySelectionEndIndex) + Point2(0, (int)text->getFont().getMaxCapitalHeight() + (int)TextFieldConst::CURSOR_HEIGHT_MARGIN_PIXEL * 2);

        selectionImage->updatePosition(Position((float)displaySelectionStartPos.X, (float)displaySelectionStartPos.Y, PIXEL, PARENT_LEFT_CENTERY, LEFT_CENTERY));
        float sizeX = std::min((float)(displaySelectionEndPos.X - displaySelectionStartPos.X), (float)maxWidthText - (float)displaySelectionStartPos.X);
        selectionImage->updateSize(Size(sizeX, (float)(displaySelectionEndPos.Y - displaySelectionStartPos.Y), PIXEL));
    }

    void TextBox::deleteSelectedText() {
        if (selectionStartIndex != cursorIndex) {
            long startDeletionIndex = (long)std::min(selectionStartIndex, cursorIndex);
            long endDeletionIndex = (long)std::max(selectionStartIndex, cursorIndex);
            originalText.erase(originalText.begin() + startDeletionIndex, originalText.begin() + endDeletionIndex);
        }

        cursorIndex = std::min(selectionStartIndex, cursorIndex);
        refreshCursorPosition(cursorIndex);
        refreshText(true);
        resetSelection();
    }

    void TextBox::prepareWidgetRendering(float dt) {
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
