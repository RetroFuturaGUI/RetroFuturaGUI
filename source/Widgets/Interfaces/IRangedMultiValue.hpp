#pragma once
#include "Signal.hpp"
#include "IRangedValue.hpp"
#include "DiagramAxis.hpp"
#include <string>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief Base for widgets that show many values inside one min/max range (Histogram, LineGraph). The values belong to the caller, so nothing is clamped - a value outside the range simply maps outside 0..1.
    class IRangedMultiValue : public IRangedValue
    {
    public:
        IRangedMultiValue(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        IRangedMultiValue() = delete;
        IRangedMultiValue(const IRangedMultiValue&) = delete;
        IRangedMultiValue(IRangedMultiValue&&) = delete;
        ~IRangedMultiValue() = default;
        auto operator =(const IRangedMultiValue&) = delete;
        auto operator =(IRangedMultiValue&&) = delete;

        /// @brief Connects a slot to be called when the value has been set
        /// @param async If true, the slot is invoked asynchronously.
        void Connect_OnDataSet(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnDataSet slot.
        void Disconnect_OnDataSet(const typename Signal<>::Slot& slot);

        /// @brief Shows data without copying it - it is read every frame, so it must stay valid, and its buffer must not move, until the next SetData.
        /// All sets are read in one type, so a set may only bring a type of its own while no other set holds values. An empty span unbinds the set.
        /// @return false when another set holds values of a different type, in which case nothing is changed.
        template<NumericValueType T> bool SetData(const uSize nthSet, std::span<const T> data, const bool emitSignal)
        {
            if(!setData(nthSet, data.data(), data.size(), GetPrimitiveTypeID<T>()))
                return false;

            if(emitSignal)
            {
                _onDataSet.Emit();
                _onDataSetAsync.EmitAsync();
            }

            return true;
        }

        /// @brief Sets whether a set shorter than the longest holds its last value up to the end of the track, instead of ending where its data does.
        void EnableClampToLastValue(const bool enable);

        /// @brief Returns whether a set shorter than the longest holds its last value up to the end of the track
        bool IsClampToLastValueEnabled() const;

        /// @brief Sets whether values are shown in hexadecimal: an integer as its value (17 is 0x11, -1 in an i8 is 0xFF),
        /// a float as its bits in full (1.0f is 0x3F800000, 1.0 is 0x3FF0000000000000).
        void ShowHexNumbers(const bool showHex);

        /// @brief Returns whether values show as hexadecimal numbers
        bool AreHexNumbersShown() const;

        /// @brief Returns the axis along the track. A number under the points or bars, by index from 0, and its title beneath
        ///        them. Hidden until GetHorizontalAxis().Show(true)
        DiagramAxis& GetHorizontalAxis();

        /// @brief Returns the axis along the track.
        const DiagramAxis& GetHorizontalAxis() const;

        /// @brief Returns the axis across the track. The values from MinValue to MaxValue, in hexadecimal for whole numbers while
        ///        ShowHexNumbers is on, and its title beside them. Hidden until GetVerticalAxis().Show(true)
        DiagramAxis& GetVerticalAxis();

        /// @brief Returns the axis across the track
        const DiagramAxis& GetVerticalAxis() const;

    protected:
        /// @brief A rectangle in the plot's frame, the track's own before the widget turns it (see plotToWorldOffset). x along
        ///        the track, y across it, centered on the track's middle
        struct PlotArea
        {
            glm::vec2
                _Center { 0.0f },
                _Size { 0.0f };
        };

        /// @brief Fits the plot between the shown axes' titles and numbers, inside the border and the inner padding, and picks
        ///        the numbers. Called before the data is laid out or drawn, since a font may come from a flavor at any time
        void layoutPlot();

        /// @brief Draws the shown axes. The lines across the plot first, then the axis lines, the numbers and the titles
        void drawAxes();

        /// @brief How many points or bars the horizontal axis numbers. The longest set's count by default
        virtual uSize getIndexCount() const;

        /// @brief Where the point or bar at index sits across the data area's width, 0 at its left edge and 1 at its right. Spread
        ///        evenly from edge to edge by default, as a LineDiagram's points
        virtual f32 getIndexFraction(const uSize index) const;

        /// @brief The room the widget keeps free inside the plot along each axis, both sides together. A LineDiagram keeps half
        ///        its widest line on every side. None by default
        virtual glm::vec2 getPlotInset() const;

        /// @brief A point in the plot's frame as an offset from the track's position on the screen. Turned with the track by
        ///        default. A vertical Histogram swaps x and y instead
        virtual glm::vec2 plotToWorldOffset(const glm::vec2& plotPoint) const;

        /// @brief A point in the plot's frame placed in the world, zOffset above the track
        glm::vec3 plotToWorld(const glm::vec2& plotPoint, const f32 zOffset) const;

        PlotArea
            _plotArea {}, //what the axes frame. The axis lines run along its left and bottom edges
            _dataArea {}; //the plot less the widget's inset. The values from MinValue to MaxValue fill its height, the points or bars its width
        
        /// @brief Nothing to clamp. The values belong to the caller and are mapped into the range when drawn
        void alignValueToRange() final override;

        /// @brief Nothing to place yet. Multi-value widgets place the indicator and graph per value when they draw
        void alignElementsToTrack() override;

        /// @brief Nothing to convert. The data belongs to the caller and brings its own type
        void convertValuesToType(const PrimitiveTypeID previousType) final override;

        /// @brief The data's type once any set holds values - the buffers can't change type, so a bound set in another type is converted to the data's instead.
        /// Without data, requestedType, the next SetData then converts the range to the data's type.
        PrimitiveTypeID resolveValueType(const PrimitiveTypeID requestedType) const final override;

        /// @return false when another set holds values of a different type, in which case nothing is changed. See SetData
        bool setData(const uSize nthSet, const void* data, const uSize count, const PrimitiveTypeID type);

        /// @brief The value at index of the nthSet, read as _valueType and converted to f32. 0 for a set or index that holds no value
        f32 getDataValueAsF32(const uSize nthSet, const uSize index) const;

        /// @brief The value at index of the nthSet as text, in its own type, so nothing is lost converting it - decimal floats as short as still reads back exactly,
        /// or hexadecimal while ShowHexNumbers is on
        std::string getDataValueAsString(const uSize nthSet, const uSize index) const;

        /// @note T must be _valueType, or the buffer is read as the wrong type - getDataValueAsF32 picks it for you
        template<NumericValueType T> T getDataValue(const uSize nthSet, const uSize index) const
        {
            if(nthSet >= _data.size() || nthSet >= _dataCount.size())
                return T{};

            if(!_data[nthSet])
                return T{};

            if(index >= _dataCount[nthSet])
                return T{};

            return static_cast<const T*>(_data[nthSet])[index];
        }

        std::vector<const void*> _data {};
        std::vector<uSize> _dataCount {};
        uSize _maxDataCount { 0 }; // the longest set's count. 0 while no set holds values
        bool
            _clampToLastValue { false },
            _hexNumbers { false };

        Signal<>
            _onDataSet,
            _onDataSetAsync;

    private:
        /// @brief A number along an axis. Where it sits across the data area (0 to 1), its text and its width in pixels
        struct AxisNumber
        {
            f32 _Fraction { 0.0f };
            std::string _Text {};
            f32 _Width { 0.0f };
        };

        /// @brief Picks the values the vertical axis numbers. SetRangeStep's step, else the smallest of 1, 2 or 5 times a power
        ///        of ten whose numbers keep apart over length pixels
        void pickValueNumbers(const f32 length);

        /// @brief Picks the indices the horizontal axis numbers. Every one, else every 2nd, 5th, 10th and so on, so they keep
        ///        apart over length pixels
        void pickIndexNumbers(const f32 length);

        /// @brief The step between the vertical axis' numbers over length pixels, the range running from low to high
        f64 chooseValueStep(const f64 low, const f64 high, const f32 length);

        /// @brief A value as a vertical axis number: whole numbers as integers (hexadecimal while ShowHexNumbers is on), others
        ///        with the given number of decimal places
        std::string formatRangeNumber(const f64 value, const u32 decimals) const;

        /// @brief Whether the data is read as a whole number type
        bool isWholeNumberType() const;

        /// @brief Half the size of a number's upright box: half its width and half the font's glyph size
        glm::vec2 halfNumberSize(DiagramAxis& axis, const std::string& number);

        /// @brief Half the size of the axis' title box, unturned. None for an empty title
        static glm::vec2 halfTitleSize(DiagramAxis& axis);

        /// @brief How far a box of halfSize, turned by degrees, reaches along direction from its center
        static f32 extentAlong(const glm::vec2& halfSize, const f32 degrees, const glm::vec2& direction);

        /// @brief The angle of a direction on the screen, in degrees
        static f32 angleOf(const glm::vec2& direction);

        /// @brief An angle turned by half a turn if needed, so a text at it reads from left to right or from the bottom up
        static f32 readableAngle(const f32 degrees);

        /// @brief How many decimal places show step exactly, at most 9
        static u32 decimalsOf(const f64 step);

        /// @brief Draws a line of the given length and width, centered on a point in the plot's frame and turned by degrees
        void drawLine(Background& line, const glm::vec2& center, const f32 length, const f32 width, const f32 degrees, const f32 zOffset);

        /// @brief Draws text with string, centered on a point in the plot's frame and turned by degrees
        void drawText(WidgetText& text, const std::string& string, const glm::vec2& center, const f32 degrees);

        /// @brief Whether a set other than nthSet holds values - those are read as _valueType, so the type can't change while one does
        bool isOtherSetBound(const uSize nthSet) const;

        DiagramAxis
            _horizontalAxis { &_projection },
            _verticalAxis { &_projection };
        std::vector<AxisNumber>
            _horizontalNumbers {},
            _verticalNumbers {};
        static constexpr f32
            _axisTextGap = 4.0f, //between a number and its axis line, and between the numbers and the title
            _rangeLineDepth = 0.011f, //over the background and the border's plane, under the data
            _axisLineDepth = 0.013f,
            _axisTextDepth = 0.015f,
            _textCenterOffset = 0.15f; //a text's middle lies this many glyph sizes below where it is placed
        static constexpr f64 _stepTolerance { 1e-9 }; //in steps. A number a rounding error off the range's end still shows
        static constexpr uSize _maxRangeNumbers { 200 }; //per axis, however small a step is set

        template<RetroFuturaGUI::NumericValueType T> static std::string formatValue(const T value, const bool hexNumbers)
        {
            if constexpr (std::same_as<T, bool>)
                return hexNumbers ? (value ? "0x1" : "0x0") : (value ? "true" : "false");
            else if constexpr (std::is_floating_point_v<T>)
            {
                if(!hexNumbers)
                    return std::format("{}", value);

                using Bits = std::conditional_t<sizeof(T) == sizeof(u32), u32, u64>;
                return std::format("0x{:0{}X}", std::bit_cast<Bits>(value), sizeof(T) * 2);
            }
            else
            {
                if(!hexNumbers)
                    return std::format("{}", value);

                return std::format("0x{:X}", static_cast<std::make_unsigned_t<T>>(value));
            }
        }
    };
}