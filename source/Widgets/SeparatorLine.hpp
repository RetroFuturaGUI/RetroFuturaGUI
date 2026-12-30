#pragma once
#include "Background.hpp"
#include "WidgetText.hpp"
#include "IWidget.hpp"
#include "config.hpp"
#include <string_view>

namespace RetroFuturaGUI
{
    class SeparatorLine final : public IWidget
    {
    public:
        SeparatorLine(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        SeparatorLine() = delete;
        SeparatorLine(const SeparatorLine&) = delete;
        SeparatorLine(SeparatorLine&&) = delete;
        auto operator =(const SeparatorLine&) = delete;
        auto operator =(SeparatorLine&&) = delete;

        void Draw() override;

        /// @brief Returns the widget's text: its string, font, colors and effects. The gap in the line holds the text and its
        ///        padding, and the text's alignment places it. Left the edge padding from the line's left end, Right as far from
        ///        its right end, Center in the middle. A caption longer than the line fills it and is cut at its ends, showing its
        ///        start, middle or end as aligned. A caption flowing in columns (GetText().SetFlow) makes the line vertical. The gap
        ///        runs down it, Left keeps it the edge padding from the top end, Right from the bottom end, and the columns are
        ///        centered across the line
        WidgetText& GetText();
        const WidgetText& GetText() const;

        /// @brief Sets how far the gap stays from the end of the line the text is aligned to (50 by default). Unused while centered,
        ///        and never more than the line leaves beside the gap
        void SetTextEdgePadding(const f32 padding);

        /// @brief Returns how far the gap stays from the end of the line the text is aligned to
        f32 GetTextEdgePadding() const;

        /// @brief Sets whether the text overlay is drawn. While it is, the line carries a gap sized
        /// to hold it, so the background gap is driven from here rather than set directly
        /// @bechaml setter
        /// @bechaml name TextShown
        void ShowText(const bool enable);

        /// @brief Returns whether the text shows in a gap in the line
        bool IsTextShown() const;

        /// @brief Returns the line's background
        Background& GetBackground();
        
        /// @brief Returns the line's background
        const Background& GetBackground() const;


    protected:
        void applySize(const Vector3& size) override;

        void applyPosition(const Vector3& position) override;

    private:
        /// @brief Sizes and places the gap the text sits in, as the text is aligned, and makes the gap the text's box
        void updateLayout();

        Background _background { &_projection };
        WidgetText _text { &_projection, [this](const WidgetTextChange) { updateLayout(); } }; //the text's size is the gap's
        f32 _textEdgePadding { 50.0f };
        bool _showText { false };
    };
}