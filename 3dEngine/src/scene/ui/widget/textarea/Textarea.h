#pragma once

#include <UrchinCommon.h>

#include "scene/ui/widget/Widget.h"
#include "scene/ui/widget/Position.h"
#include "scene/ui/widget/text/Text.h"
#include "scene/ui/widget/container/Container.h"

namespace urchin {

    class Textarea final : public Widget {
        public:
            static std::shared_ptr<Textarea> create(Widget*, Position, Size, std::string);

            void uninitialize() override;
            WidgetType getWidgetType() const override;

            std::string getText() const;
            const Text& getTextWidget() const;
            void updateText(const std::string&);

            void setAllowedCharacters(const std::string&);
            void setMaxCharacter(unsigned int);
            unsigned int getMaxCharacter() const;
            unsigned int getCharacterCount() const;

        private:
            Textarea(Position, Size, std::string);

            void createOrUpdateWidget() override;
            bool requireRenderer() const override;
            void prepareWidgetRendering(float) override;

            bool onKeyPressEvent(InputKey) override;
            bool onKeyReleaseEvent(InputKey) override;
            bool onCharEvent(char32_t) override;
            bool onMouseMoveEvent(int, int) override;
            void onResetStateEvent() override;
            void onGameControllerFocusUpdate() override;

            bool isCharacterAllowed(char32_t) const;
            bool isMaxCharacterReach() const;

            void refreshText(bool);
            Point2<int> computeCursorPosition(std::size_t, WordCutIndexPositioning = WordCutIndexPositioning::BEGIN_OF_NEXT_LINE) const;
            void refreshCursorPosition(std::size_t);
            void adjustScrollToCursor() const;
            std::size_t computeCursorIndex(int, int) const;

            bool isCtrlKeyPressed() const;
            bool hasTextSelected() const;
            void resetSelection();
            void resetDisplaySelection();
            void displaySelection();
            void deleteSelectedText();

            //properties
            std::string skinName;
            std::vector<char32_t> allowedCharacters;
            int maxCharacter;

            //display information
            std::shared_ptr<Container> textContainer;
            float scrollbarWidthInPixel;
            std::shared_ptr<Text> text;
            std::shared_ptr<Container> textZone; //invisible widget covering the text and its line margins: define the height to scroll
            std::vector<char32_t> originalText; //original text of the textarea
            std::shared_ptr<StaticBitmap> cursor;
            std::size_t cursorIndex; //index of the cursor in 'originalText'
            Point2<int> cursorPosition; //position (in pixel) of the cursor in 'text'
            float cursorBlink;

            //selection
            bool selectModeOn;
            std::size_t selectionStartIndex; //index of the cursor in 'originalText'
            std::shared_ptr<Texture> selectionTexture;
            std::vector<std::shared_ptr<StaticBitmap>> selectionImages;
            bool ctrlLeftKeyPressed;
            bool ctrlRightKeyPressed;

            //state
            enum TextareaStates {
                ACTIVE,
                INACTIVE
            };
            TextareaStates state;

            //visual
            std::shared_ptr<Texture> texTextareaDefault;
            std::shared_ptr<Texture> texTextareaFocus;
            std::shared_ptr<Texture> texCursorAlbedo;
    };

}
