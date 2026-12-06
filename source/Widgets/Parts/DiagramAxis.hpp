#pragma once
#include "IncludeHelper.hpp"
#include "Background.hpp"
#include "WidgetText.hpp"
#include <string>
#include <unordered_map>

namespace RetroFuturaGUI
{
    /// @brief One axis of a diagram (LineDiagram, Histogram). Its title, the numbers along it, the lines across the plot at
    ///        every number and the axis line along the plot's edge. The diagram owns two and hands them out through
    ///        GetHorizontalAxis() and GetVerticalAxis(), so one is styled as lineDiagram.GetVerticalAxis().GetRangeLines().SetColors(...).
    ///        Hidden until Show(true). A hidden axis takes no room from the plot
    class DiagramAxis final
    {
    public:
        explicit DiagramAxis(Projection* projection);
        DiagramAxis() = delete;
        DiagramAxis(const DiagramAxis&) = delete;
        DiagramAxis(DiagramAxis&&) = delete;
        ~DiagramAxis() = default;
        auto operator =(const DiagramAxis&) = delete;
        auto operator =(DiagramAxis&&) = delete;

        /// @brief Shows or hides the axis. Hidden by default. A shown axis takes the room for its title and numbers from the plot
        /// @bechaml setter
        /// @bechaml name Shown
        void Show(const bool show);

        /// @brief Returns whether the axis is shown
        bool IsShown() const;

        /// @brief Returns the axis title. GetTitle().SetString(...). It runs along the axis, so the
        ///        vertical axis' title reads from the bottom up. An empty title takes no room
        WidgetText& GetTitle();

        /// @brief Returns the axis title.
        const WidgetText& GetTitle() const;

        /// @brief Returns the numbers along the axis. Their font, colors and effects. The diagram writes their strings
        WidgetText& GetRangeNumbers();

        /// @brief Returns the numbers along the axis
        const WidgetText& GetRangeNumbers() const;

        /// @brief Returns the lines across the plot at every number: their colors, fill and effects. Faint white by default
        Background& GetRangeLines();

        /// @brief Returns the lines across the plot at every number
        const Background& GetRangeLines() const;

        /// @brief Returns the axis line along the plot's edge. Gray by default
        Background& GetAxisLine();

        /// @brief Returns the axis line along the plot's edge
        const Background& GetAxisLine() const;

        /// @brief Shows or hides the lines across the plot at every number, while the axis is shown. Shown by default
        /// @bechaml setter
        /// @bechaml name RangeLinesShown
        void ShowRangeLines(const bool show);

        /// @brief Returns whether the lines across the plot show
        bool AreRangeLinesShown() const;

        /// @brief Sets how wide the lines across the plot are, in pixels. 1 by default
        void SetRangeLineWidth(const f32 width);

        /// @brief Returns how wide the lines across the plot are, in pixels
        f32 GetRangeLineWidth() const;

        /// @brief Sets how wide the axis line is, in pixels. 2 by default. 0 hides it
        void SetAxisLineWidth(const f32 width);

        /// @brief Returns how wide the axis line is, in pixels
        f32 GetAxisLineWidth() const;

        /// @brief Sets the distance between two numbers. In the data's units on the value axis, in points or bars on the
        ///        index axis, where it is rounded to a whole number. 0 (the default) picks the smallest step of 1, 2 or 5 times
        ///        a power of ten whose numbers don't crowd each other
        void SetRangeStep(const f64 step);

        /// @brief Returns the distance between two numbers as set, 0 while it is picked automatically
        f64 GetRangeStep() const;

    //Called by the owning widget
        /// @brief Has the colors move to new values over the widget's transitions
        /// @bechaml internal
        void SetTransitionSettings(const TransitionSettings* settings);

    private:
        friend class IRangedMultiValue; //lays the axis out and draws it
        friend class GraphHolder; //draws it along an edge of its box

        /// @brief The width of a number in the numbers' font, in pixels: measured once per string and font
        f32 measureNumber(const std::string& number);

        WidgetText
            _title,
            _rangeNumbers;
        Background
            _rangeLines,
            _axisLine;
        std::unordered_map<std::string, f32> _numberWidths {};
        static constexpr uSize _maxMeasuredNumbers { 512 };
        std::string _measuredFont {};
        f64 _rangeStep { 0.0 };
        f32
            _rangeLineWidth { 1.0f },
            _axisLineWidth { 2.0f };
        bool
            _isShown { false },
            _areRangeLinesShown { true };
    };
}