#pragma once
#include "IContainer.hpp"
#include "WidgetText.hpp"
#include "Lasagna.hpp"
#include "Background.hpp"
#include "RadioButton.hpp"
#include "Label.hpp"
#include "config.hpp"
#include "IntVector2.hpp"
#include "Vector3.hpp"
#include "Vector2.hpp"
#include <memory>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    class RadioButton;

    class RadioButtonGroup final : public IWidget, public IContainer
    {
    public:
        /// @brief Constructs a RadioButtonGroup under the given parent widget/window.
        RadioButtonGroup(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        RadioButtonGroup(const RadioButtonGroup&) = delete;
        RadioButtonGroup(RadioButton&&) = delete;
        ~RadioButtonGroup() = default;
        auto operator =(const RadioButtonGroup&) = delete;
        auto operator =(RadioButtonGroup&&) = delete;

        void Draw() override;

        /// @brief deselcts all registered RadioButtons except the passed one
        /// @param a pointer of the RadioButton to stay checked
        void DeselectOthers(RadioButton* activeRadioButton);

        /// @brief Builds a RadioButton with its Label (RadioButton::GetLabel), the label showing the button's name until its text
        ///        is set. It is placed in the given cell
        /// @param index Row and column of the cell. SetAxisDefinitions has to have made the cell first.
        /// @return The button, or nullptr, building nothing, when the cell is outside the grid or taken, or the name is taken.
        /// @warning Call from the GUI thread only: a widget creates OpenGL objects, and those must stay on the context's thread.
        /// @bechaml add
        RadioButton* AddRadioButton(std::string_view name, const IntVector2& index);

        /// @brief Sets the label based on a cell's name.
        void SetLabel(std::string_view name, std::string_view label, const bool emitSignal);

        /// @brief Removes the RadioButton with the given name and its Label, and frees their cell at once
        /// @return false when no button has that name.
        bool RemoveRadioButton(std::string_view name);

        /// @brief Returns the RadioButton with the given name, or nullptr when there is none.
        RadioButton* GetRadioButton(std::string_view name) const;

        /// @brief Returns the Label of the RadioButton with the given name, or nullptr when there is none.
        Label* GetRadioButtonLabel(std::string_view radioButtonName) const;

        /// @brief Returns the widget's text: its string, font, colors and effects.
        WidgetText& GetText();
        const WidgetText& GetText() const;

        /// @brief Sets the Grid according to the axis definitions, each track a share of the group's size. Radio buttons in cells
        ///        the new grid still has keep them. The others are removed with their labels
        /// @bechaml name Rows
        /// @bechaml group Rows Columns
        /// @bechaml default columnDefinitions=1
        void SetAxisDefinitions(std::span<const f32> rowDefinitions, std::span<const f32> columnDefinitions);

        /// @brief Returns the row tracks, each a share of the group's height
        const std::vector<f32>& GetRowDefinitions() const;

        /// @brief Returns the column tracks, each a share of the group's width
        const std::vector<f32>& GetColumnDefinitions() const;

        /// @brief Sets how each cell's radio button + label pair is aligned within the cell's width.
        void SetGridContentAlignment(const TextAlignment alignment);

        /// @brief Returns how each cell's radio button + label pair is aligned within the cell's width
        TextAlignment GetGridContentAlignment() const;

        /// @brief Sets how much each cell's RadioButton + Label should be away from the border's inner edge
        /// @param pixels (const f32): Distance in pixels
        void SetGridContentPadding(const f32 pixels);

        /// @brief Returns how far each cell's RadioButton + Label stays from the border's inner edge, in pixels
        f32 GetGridContentPadding() const;

        /// @brief Sets the label's horizontal offset from the left edge of the group's border gap.
        /// @param pixels Distance in pixels.
        void SetLabelLeftPadding(const f32 pixels);

        /// @brief Returns the label's horizontal offset from the left edge of the group's border gap, in pixels
        f32 GetLabelLeftPadding() const;

        /// @brief Returns the button group's background, drawn inside its border and laid out with it, so a caption lowers
        ///        both. Transparent until styled.
        Background& GetBackground();
        const Background& GetBackground() const;

        /// @brief Returns the button group's border
        Border& GetBorder();

        /// @brief Returns the button group's border
        const Border& GetBorder() const;

    protected:
        /// @brief Sets the size of the radio button group.
        void applySize(const Vector3& size) override;

        /// @brief Sets the world position of the radio button group.
        void applyPosition(const Vector3& position) override;

    private:
        /// @brief Sweeps the removed buttons, then passes the frame's input on to every button and its label.
        void interact() override;

        /// @brief The first widget inside it to select for a Carousel it is on
        IWidget* findSelectableChild() override;

        /// @brief Passes the frame's update on to every widget, hidden ones included.
        void update() override;

        struct GridCell
        {
            Vector2 _Position {};
            Vector2 _Size {};
            std::unique_ptr<RadioButton> _RadioButton { nullptr }; //with its label.
            Vector3 _LaidOutWidths { -1.0f }; //the button's width, the gap and the label's width the cell was laid out with.
        };

        /// @brief The widths a cell's content is laid out by. The button's, the label's padding between the two, and the label's text. Zero for an empty cell
        static Vector3 getContentWidths(const GridCell& cell);

        /// @brief The cell holding the RadioButton with the given name, or nullptr.
        GridCell* findCell(std::string_view name);
        const GridCell* findCell(std::string_view name) const;

        /// @brief Keeps the cell's button and label until the next Interact, and empties the cell.
        void releaseCell(GridCell& cell);

        void updateLabelLayout();
        void updateGridLayout();

        Background _background { &_projection };
        Border _border { &_projection };
        WidgetText _text { &_projection, [this](const WidgetTextChange) { updateLabelLayout(); } };
        f32 
            _textLeftPadding { 0.0f },
            _borderPadding { 0.0f };
        TextAlignment _gridContentAlignment { TextAlignment::Center };
        std::vector<f32>
            _rowDefinitions {},
            _columnDefinitions {};
        std::vector<std::vector<GridCell>> _grid {};
        std::vector<std::unique_ptr<IWidget>> _removedWidgets {}; //destroyed at the start of the next Interact
    };
}