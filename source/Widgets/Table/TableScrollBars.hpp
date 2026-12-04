#pragma once
#include "Slider.hpp"
#include "Table.hpp"
#include "WidgetReference.hpp"

namespace RetroFuturaGUI
{
    /// @brief Keeps a Table and the Sliders that scroll it in step both ways
    class TableScrollBars final
    {
    public:
        /// @brief Links the table to its sliders for as long as this lives, either slider may be missing. Turns the vertical one
        ///        upright and inverted, so it rests at the top, and the horizontal one along the table, and gives both an F32
        ///        range from 0
        TableScrollBars(Table& table, Slider* vertical, Slider* horizontal);
        TableScrollBars() = delete;
        TableScrollBars(const TableScrollBars&) = delete;
        TableScrollBars(TableScrollBars&&) = delete;
        ~TableScrollBars() = default;
        auto operator =(const TableScrollBars&) = delete;
        auto operator =(TableScrollBars&&) = delete;

        /// @brief Once a frame, after the input: scrolls the table to a slider the user moved, else moves the sliders to where
        ///        the table is scrolled, and fits their ranges and indicators to its content. A slider turned or given another
        ///        minimum since, by markup or code, is put back as the constructor set it
        void Follow();

        /// @brief Returns whether the table's content reaches past its view on the axis: x across, y down. False without a table
        bool IsOverflowing(const bool vertical) const;

    private:
        /// @brief A slider and what it was last given, so a value it holds that differs was set by the user
        struct Bar
        {
            WidgetReference<Slider> _Slider { nullptr };
            IRangedValue::Orientation _Orientation { IRangedValue::Orientation::Horizontal };
            IRangedValue::TrackDirection _Direction { IRangedValue::TrackDirection::Normal };
            f32
                _ShownValue { 0.0f },
                _ShownMax { -1.0f },
                _ShownShare { -1.0f };
        };

        /// @brief Follows one axis. Returns the value the user moved the slider to, else a negative number
        static f32 followBar(Bar& bar, const f32 scroll, const f32 maxScroll, const f32 extent);

        /// @brief A bar for the slider, turned as given and with an F32 range from 0
        static Bar makeBar(Slider* slider, const IRangedValue::Orientation orientation, const IRangedValue::TrackDirection direction);

        /// @brief Turns the slider back as the bar has it, with its range from 0 again, where something else changed them
        static void keepShape(const Bar& bar, Slider& slider);

        static constexpr f32 _minimumShare { 8.0f }; //percent of the track an indicator takes at least, to stay easy to grab

        const WidgetReference<Table> _table;
        Bar
            _vertical,
            _horizontal;
    };
}