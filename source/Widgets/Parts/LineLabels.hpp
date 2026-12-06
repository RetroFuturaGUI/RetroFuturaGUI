#pragma once
#include "IncludeHelper.hpp"
#include "WidgetText.hpp"

namespace RetroFuturaGUI
{
    /// @brief The labels a line graph (LineDiagram, Line3dGraph) shows at the start of its lines (LineLabelMask::Always)
    class LineLabels final
    {
    public:
        explicit LineLabels(Projection* projection);
        LineLabels() = delete;
        LineLabels(const LineLabels&) = delete;
        LineLabels(LineLabels&&) = delete;
        ~LineLabels() = default;
        auto operator =(const LineLabels&) = delete;
        auto operator =(LineLabels&&) = delete;

        /// @brief Returns the text: its colors (see EnableLineColor), fills and effects. Its strings are the lines' labels, and
        ///        its font the graph's label font (SetLabelFontFamily)
        WidgetText& GetText();

        /// @brief Returns the text.
        const WidgetText& GetText() const;

        /// @brief Sets whether each label takes its line's color (the default) or shows the text's own colors
        /// @bechaml setter
        /// @bechaml name LineColor
        void EnableLineColor(const bool enable);

        /// @brief Returns whether each label takes its line's color
        bool IsLineColorEnabled() const;

    //Called by the owning widget
        /// @brief Has the colors move to new values over the widget's transitions
        void SetTransitionSettings(const TransitionSettings* settings);

    private:
        WidgetText _text;
        bool _isLineColorEnabled { true };
    };
}