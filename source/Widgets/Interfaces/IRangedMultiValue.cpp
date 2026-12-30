#include "IRangedMultiValue.hpp"
#include "Surface.hpp"
#include "Math.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <format>
#include <limits>
#include <string>
#include <type_traits>

RetroFuturaGUI::IRangedMultiValue::IRangedMultiValue(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IRangedValue(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _horizontalAxis.SetTransitionSettings(&_transitionSettings);
    _verticalAxis.SetTransitionSettings(&_transitionSettings);
    useSubPartFlavors(_horizontalAxis.GetTitle(), StylePart::HorizontalAxisTitle);
    useSubPartFlavors(_horizontalAxis.GetRangeNumbers(), StylePart::HorizontalAxisRangeNumbers);
    useSubPartFlavors(_horizontalAxis.GetRangeLines(), StylePart::HorizontalAxisRangeLines);
    useSubPartFlavors(_horizontalAxis.GetAxisLine(), StylePart::HorizontalAxisLine);
    useSubPartFlavors(_verticalAxis.GetTitle(), StylePart::VerticalAxisTitle);
    useSubPartFlavors(_verticalAxis.GetRangeNumbers(), StylePart::VerticalAxisRangeNumbers);
    useSubPartFlavors(_verticalAxis.GetRangeLines(), StylePart::VerticalAxisRangeLines);
    useSubPartFlavors(_verticalAxis.GetAxisLine(), StylePart::VerticalAxisLine);
}

RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::IRangedMultiValue::GetHorizontalAxis()
{
    return _horizontalAxis;
}

const RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::IRangedMultiValue::GetHorizontalAxis() const
{
    return _horizontalAxis;
}

RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::IRangedMultiValue::GetVerticalAxis()
{
    return _verticalAxis;
}

const RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::IRangedMultiValue::GetVerticalAxis() const
{
    return _verticalAxis;
}

void RetroFuturaGUI::IRangedMultiValue::Connect_OnDataSet(const typename Signal<>::Slot& slot, const bool async)
{
    if (async)
        _onDataSetAsync.Connect(slot);
    else
        _onDataSet.Connect(slot);
}

void RetroFuturaGUI::IRangedMultiValue::Disconnect_OnDataSet(const typename Signal<>::Slot& slot)
{
    _onDataSet.Disconnect(slot);
    _onDataSetAsync.Disconnect(slot);
}

void RetroFuturaGUI::IRangedMultiValue::EnableClampToLastValue(const bool enable)
{
    _clampToLastValue = enable;
}

bool RetroFuturaGUI::IRangedMultiValue::IsClampToLastValueEnabled() const
{
    return _clampToLastValue;
}

void RetroFuturaGUI::IRangedMultiValue::ShowHexNumbers(const bool show)
{
    _hexNumbers = show;
}

bool RetroFuturaGUI::IRangedMultiValue::AreHexNumbersShown() const
{
    return _hexNumbers;
}

bool RetroFuturaGUI::IRangedMultiValue::setData(const uSize nthSet, const void* data, const uSize count, const PrimitiveTypeID type)
{
    // Every set is read as _valueType, so the type may only change while no other set holds values. Unbinding brings no values, so it is always allowed.
    if(0 != count && type != _valueType && isOtherSetBound(nthSet))
        return false;

    if(_data.size() < nthSet + 1)
        _data.resize(nthSet + 1);

    if(_dataCount.size() < nthSet + 1)
        _dataCount.resize(nthSet + 1);

    _data[nthSet] = data;
    _dataCount[nthSet] = count;
    _maxDataCount = (std::ranges::max)(_dataCount);

    if(0 != count)
        setValueType(type);

    alignElementsToTrack();
    return true;
}

f32 RetroFuturaGUI::IRangedMultiValue::getDataValueAsF32(const uSize nthSet, const uSize index) const
{
    switch(_valueType)
    {
        case PrimitiveTypeID::Bool:
            return getDataValue<bool>(nthSet, index) ? 1.0f : 0.0f;
        case PrimitiveTypeID::Int8:
            return static_cast<f32>(getDataValue<i8>(nthSet, index));
        case PrimitiveTypeID::Int16:
            return static_cast<f32>(getDataValue<i16>(nthSet, index));
        case PrimitiveTypeID::Int32:
            return static_cast<f32>(getDataValue<i32>(nthSet, index));
        case PrimitiveTypeID::Int64:
            return static_cast<f32>(getDataValue<i64>(nthSet, index));
        case PrimitiveTypeID::UInt8:
            return static_cast<f32>(getDataValue<u8>(nthSet, index));
        case PrimitiveTypeID::UInt16:
            return static_cast<f32>(getDataValue<u16>(nthSet, index));
        case PrimitiveTypeID::UInt32:
            return static_cast<f32>(getDataValue<u32>(nthSet, index));
        case PrimitiveTypeID::UInt64:
            return static_cast<f32>(getDataValue<u64>(nthSet, index));
        case PrimitiveTypeID::Float64:
            return saturatingCast<f32>(getDataValue<f64>(nthSet, index)); // beyond f32's range a plain cast is undefined behavior
        default: // Float32
            return getDataValue<f32>(nthSet, index);
    }
}

std::string RetroFuturaGUI::IRangedMultiValue::getDataValueAsString(const uSize nthSet, const uSize index) const
{
    switch(_valueType)
    {
        case PrimitiveTypeID::Bool:
            return formatValue(getDataValue<bool>(nthSet, index), _hexNumbers);
        case PrimitiveTypeID::Int8:
            return formatValue(getDataValue<i8>(nthSet, index), _hexNumbers);
        case PrimitiveTypeID::Int16:
            return formatValue(getDataValue<i16>(nthSet, index), _hexNumbers);
        case PrimitiveTypeID::Int32:
            return formatValue(getDataValue<i32>(nthSet, index), _hexNumbers);
        case PrimitiveTypeID::Int64:
            return formatValue(getDataValue<i64>(nthSet, index), _hexNumbers);
        case PrimitiveTypeID::UInt8:
            return formatValue(getDataValue<u8>(nthSet, index), _hexNumbers);
        case PrimitiveTypeID::UInt16:
            return formatValue(getDataValue<u16>(nthSet, index), _hexNumbers);
        case PrimitiveTypeID::UInt32:
            return formatValue(getDataValue<u32>(nthSet, index), _hexNumbers);
        case PrimitiveTypeID::UInt64:
            return formatValue(getDataValue<u64>(nthSet, index), _hexNumbers);
        case PrimitiveTypeID::Float64:
            return formatValue(getDataValue<f64>(nthSet, index), _hexNumbers);
        default: // Float32
            return formatValue(getDataValue<f32>(nthSet, index), _hexNumbers);
    }
}

bool RetroFuturaGUI::IRangedMultiValue::isOtherSetBound(const uSize nthSet) const
{
    for(uSize i { 0 }; i < _dataCount.size(); ++i)
    {
        if(i != nthSet && 0 != _dataCount[i])
            return true;
    }

    return false;
}

void RetroFuturaGUI::IRangedMultiValue::alignValueToRange()
{
}

void RetroFuturaGUI::IRangedMultiValue::alignElementsToTrack()
{
}

void RetroFuturaGUI::IRangedMultiValue::convertValuesToType(const PrimitiveTypeID)
{
}

RetroFuturaGUI::PrimitiveTypeID RetroFuturaGUI::IRangedMultiValue::resolveValueType(const PrimitiveTypeID requestedType) const
{
    if(0 == _maxDataCount)
        return requestedType;

    return _valueType;
}

void RetroFuturaGUI::IRangedMultiValue::layoutPlot()
{
    //The plot's own axes on the screen, turned or swapped for a vertical widget
    const Vector2
        content { getContentSize() },
        inset { getPlotInset() },
        alongX { plotToWorldOffset(Vector2(1.0f, 0.0f)) },
        alongY { plotToWorldOffset(Vector2(0.0f, 1.0f)) };
    f32
        left { 0.0f },
        right { 0.0f },
        bottom { 0.0f },
        top { 0.0f };

    _horizontalNumbers.clear();
    _verticalNumbers.clear();

    //Below the plot come the axis line, the numbers and the title. The last number reaches past the plot's right edge by half its width
    if(_horizontalAxis.IsShown())
    {
        bottom += _horizontalAxis._axisLineWidth * 0.5f;
        const uSize indexCount { getIndexCount() };

        if(0 < indexCount)
        {
            const Vector2 numberHalf { halfNumberSize(_horizontalAxis, std::to_string(indexCount - 1)) }; //the last index has the most digits
            bottom += _axisTextGap + extentAlong(numberHalf, 0.0f, alongY) * 2.0f;
            right = extentAlong(numberHalf, 0.0f, alongX);
        }

        const Vector2 titleHalf { halfTitleSize(_horizontalAxis) };

        if(0.0f < titleHalf._X)
            bottom += _axisTextGap + extentAlong(titleHalf, readableAngle(angleOf(alongX)), alongY) * 2.0f;
    }

    //Left of the plot come the axis line, the numbers and the title. The top number reaches above the plot by half its height
    if(_verticalAxis.IsShown())
    {
        left += _verticalAxis._axisLineWidth * 0.5f;
        const Vector2 titleHalf { halfTitleSize(_verticalAxis) };

        if(0.0f < titleHalf._X)
            left += _axisTextGap + extentAlong(titleHalf, readableAngle(angleOf(alongY)), alongX) * 2.0f;

        top = extentAlong(halfNumberSize(_verticalAxis, formatRangeNumber(readAs<f64>(_maxValue), 0)), 0.0f, alongY); //a guess until the numbers are picked
        pickValueNumbers(std::max(content._Y - bottom - top - inset._Y, 0.0f));
        const f32 glyphHalf { _verticalAxis._rangeNumbers.GetElement().GetGlyphSize() * 0.5f };
        f32 widestNumber { 0.0f };

        for(const AxisNumber& number : _verticalNumbers)
        {
            const Vector2 numberHalf { number._Width * 0.5f, glyphHalf };
            widestNumber = std::max(widestNumber, extentAlong(numberHalf, 0.0f, alongX) * 2.0f);
            top = std::max(top, extentAlong(numberHalf, 0.0f, alongY));
        }

        if(!_verticalNumbers.empty())
            left += _axisTextGap + widestNumber;
    }

    const Vector2
        plotMin { -content * 0.5f + Vector2(left, bottom) },
        plotMax { content * 0.5f - Vector2(right, top) },
        plotSize { Vector2::Maximum(plotMax - plotMin, Vector2(0.0f)) };

    _plotArea = PlotArea { ._Center = (plotMin + plotMax) * 0.5f, ._Size = plotSize };
    _dataArea = PlotArea { ._Center = _plotArea._Center, ._Size = Vector2::Maximum(plotSize - inset, Vector2(0.0f)) };

    if(_horizontalAxis.IsShown())
        pickIndexNumbers(_dataArea._Size._X);
}

void RetroFuturaGUI::IRangedMultiValue::pickValueNumbers(const f32 length)
{
    _verticalNumbers.clear();

    const f64
        minValue { readAs<f64>(_minValue) },
        maxValue { readAs<f64>(_maxValue) },
        low { (std::min)(minValue, maxValue) },
        high { (std::max)(minValue, maxValue) };

    if(!std::isfinite(low) || !std::isfinite(high))
        return;

    const f64 step { chooseValueStep(low, high, length) };

    if(0.0 >= step)
        return; //a range without length has nothing to number

    const u32 decimals { decimalsOf(step) };
    const f64 first { std::ceil(low / step - _stepTolerance) * step };

    for(uSize index { 0 }; index < _maxRangeNumbers; ++index)
    {
        const f64 value { first + step * static_cast<f64>(index) };

        if(value > high + step * _stepTolerance)
            break;

        std::string text { formatRangeNumber(value, decimals) };
        const f32 width { _verticalAxis.measureNumber(text) };
        _verticalNumbers.push_back(AxisNumber { ._Fraction = getRangeFraction(value), ._Text = std::move(text), ._Width = width });
    }
}

f64 RetroFuturaGUI::IRangedMultiValue::chooseValueStep(const f64 low, const f64 high, const f32 length)
{
    const f64 range { high - low };

    if(!(0.0 < range))
        return 0.0;

    const f64 ownStep { _verticalAxis._rangeStep };

    if(0.0 < ownStep && range / ownStep <= static_cast<f64>(_maxRangeNumbers))
        return ownStep;

    //From a thousandth of the range up, the first step whose numbers keep a gap between them. The widest numbers are mostly the ends
    const Vector2 alongY { plotToWorldOffset(Vector2(0.0f, 1.0f)) };
    const f64 pixelsPerUnit { static_cast<f64>(length) / range };
    const bool isWhole { isWholeNumberType() };
    f64 power { std::pow(10.0, std::floor(std::log10(range)) - 3.0) };

    for(uSize decade { 0 }; 8 > decade; ++decade, power *= 10.0)
    {
        for(const f64 multiple : { 1.0, 2.0, 5.0 })
        {
            const f64 step { multiple * power };

            if(isWhole && 1.0 > step)
                continue;

            if(range / step > static_cast<f64>(_maxRangeNumbers))
                continue;

            const u32 decimals { decimalsOf(step) };
            const f32
                lowExtent { extentAlong(halfNumberSize(_verticalAxis, formatRangeNumber(std::ceil(low / step - _stepTolerance) * step, decimals)), 0.0f, alongY) },
                highExtent { extentAlong(halfNumberSize(_verticalAxis, formatRangeNumber(std::floor(high / step + _stepTolerance) * step, decimals)), 0.0f, alongY) },
                needed { std::max(lowExtent, highExtent) * 2.0f + _axisTextGap };

            if(step * pixelsPerUnit >= static_cast<f64>(needed))
                return step;
        }
    }

    return range;
}

void RetroFuturaGUI::IRangedMultiValue::pickIndexNumbers(const f32 length)
{
    _horizontalNumbers.clear();
    const uSize count { getIndexCount() };

    if(0 == count)
        return;

    const Vector2 alongX { plotToWorldOffset(Vector2(1.0f, 0.0f)) };
    const f32
        pitch { 1 < count ? (getIndexFraction(1) - getIndexFraction(0)) * length : length }, //pixels from one point or bar to the next
        needed { extentAlong(halfNumberSize(_horizontalAxis, std::to_string(count - 1)), 0.0f, alongX) * 2.0f + _axisTextGap };
    uSize step { 1 };

    if(0.0 < _horizontalAxis._rangeStep)
        step = (std::max)(static_cast<uSize>(std::llround(_horizontalAxis._rangeStep)), uSize { 1 });
    else
    {
        //Every index, else every 2nd, 5th, 10th, 20th and so on. The first that keeps a gap between the numbers
        bool isFound { false };

        for(uSize power { 1 }; !isFound && power <= count; power *= 10)
        {
            for(const uSize multiple : { uSize { 1 }, uSize { 2 }, uSize { 5 } })
            {
                step = multiple * power;
                isFound = static_cast<f32>(step) * pitch >= needed;

                if(isFound)
                    break;
            }
        }
    }

    for(uSize index { 0 }; index < count && _horizontalNumbers.size() < _maxRangeNumbers; index += step)
    {
        std::string text { std::to_string(index) };
        const f32 width { _horizontalAxis.measureNumber(text) };
        _horizontalNumbers.push_back(AxisNumber { ._Fraction = getIndexFraction(index), ._Text = std::move(text), ._Width = width });
    }
}

void RetroFuturaGUI::IRangedMultiValue::drawAxes()
{
    const bool
        showsHorizontal { _horizontalAxis.IsShown() },
        showsVertical { _verticalAxis.IsShown() };

    if(!showsHorizontal && !showsVertical)
        return;

    const Vector2
        alongX { plotToWorldOffset(Vector2(1.0f, 0.0f)) },
        alongY { plotToWorldOffset(Vector2(0.0f, 1.0f)) },
        contentMin { -getContentSize() * 0.5f },
        plotMin { _plotArea._Center - _plotArea._Size * 0.5f },
        dataMin { _dataArea._Center - _dataArea._Size * 0.5f };
    const f32
        angleX { angleOf(alongX) },
        angleY { angleOf(alongY) },
        horizontalLineWidth { showsHorizontal ? _horizontalAxis._axisLineWidth : 0.0f },
        verticalLineWidth { showsVertical ? _verticalAxis._axisLineWidth : 0.0f };

    //The lines across the plot: up from every index number, along from every value number.
    if(showsHorizontal && _horizontalAxis._areRangeLinesShown)
        for(const AxisNumber& number : _horizontalNumbers)
            drawLine(_horizontalAxis._rangeLines, Vector2(dataMin._X + number._Fraction * _dataArea._Size._X, _plotArea._Center._Y), _plotArea._Size._Y, _horizontalAxis._rangeLineWidth, angleY, _rangeLineDepth);

    if(showsVertical && _verticalAxis._areRangeLinesShown)
        for(const AxisNumber& number : _verticalNumbers)
            drawLine(_verticalAxis._rangeLines, Vector2(_plotArea._Center._X, dataMin._Y + number._Fraction * _dataArea._Size._Y), _plotArea._Size._X, _verticalAxis._rangeLineWidth, angleX, _rangeLineDepth);

    //The axis lines along the plot's bottom and left edges. Each reaches under the other's half, so the corner is closed
    if(0.0f < horizontalLineWidth)
        drawLine(_horizontalAxis._axisLine, Vector2(_plotArea._Center._X - verticalLineWidth * 0.25f, plotMin._Y), _plotArea._Size._X + verticalLineWidth * 0.5f, horizontalLineWidth, angleX, _axisLineDepth);

    if(0.0f < verticalLineWidth)
        drawLine(_verticalAxis._axisLine, Vector2(plotMin._X, _plotArea._Center._Y - horizontalLineWidth * 0.25f), _plotArea._Size._Y + horizontalLineWidth * 0.5f, verticalLineWidth, angleY, _axisLineDepth);

    //The numbers beyond the axis lines, then the titles at the edges of the content area
    if(showsHorizontal)
    {
        const f32 glyphHalf { _horizontalAxis._rangeNumbers.GetElement().GetGlyphSize() * 0.5f };

        for(const AxisNumber& number : _horizontalNumbers)
        {
            const f32 reach { extentAlong(Vector2(number._Width * 0.5f, glyphHalf), 0.0f, alongY) };
            drawText(_horizontalAxis._rangeNumbers, number._Text, Vector2(dataMin._X + number._Fraction * _dataArea._Size._X, plotMin._Y - horizontalLineWidth * 0.5f - _axisTextGap - reach), 0.0f);
        }

        const Vector2 titleHalf { halfTitleSize(_horizontalAxis) };

        if(0.0f < titleHalf._X)
        {
            const f32 degrees { readableAngle(angleX) };
            drawText(_horizontalAxis._title, _horizontalAxis._title.GetString(), Vector2(_plotArea._Center._X, contentMin._Y + extentAlong(titleHalf, degrees, alongY)), degrees);
        }
    }

    if(showsVertical)
    {
        const f32 glyphHalf { _verticalAxis._rangeNumbers.GetElement().GetGlyphSize() * 0.5f };

        //Each number ends at the same distance from the axis line, so they line up on the right
        for(const AxisNumber& number : _verticalNumbers)
        {
            const f32 reach { extentAlong(Vector2(number._Width * 0.5f, glyphHalf), 0.0f, alongX) };
            drawText(_verticalAxis._rangeNumbers, number._Text, Vector2(plotMin._X - verticalLineWidth * 0.5f - _axisTextGap - reach, dataMin._Y + number._Fraction * _dataArea._Size._Y), 0.0f);
        }

        const Vector2 titleHalf { halfTitleSize(_verticalAxis) };

        if(0.0f < titleHalf._X)
        {
            const f32 degrees { readableAngle(angleY) };
            drawText(_verticalAxis._title, _verticalAxis._title.GetString(), Vector2(contentMin._X + extentAlong(titleHalf, degrees, alongX), _plotArea._Center._Y), degrees);
        }
    }
}

void RetroFuturaGUI::IRangedMultiValue::drawLine(Background& line, const Vector2& center, const f32 length, const f32 width, const f32 degrees, const f32 zOffset)
{
    if(0.0f >= length || 0.0f >= width)
        return;

    line.SetSize(Vector2(length, width));
    line.SetRotation(Vector3(0.0f, 0.0f, degrees));
    line.SetPosition(plotToWorld(center, zOffset));
    line.Draw();
}

void RetroFuturaGUI::IRangedMultiValue::drawText(WidgetText& text, const std::string& string, const Vector2& center, const f32 degrees)
{
    if(string != text.GetString())
        text.SetString(string, false);

    Text& element { text.GetElement() };
    const f32
        glyphSize { element.GetGlyphSize() },
        radians { Math::DegreesToRadians(degrees) };
    const Vector2 up { -std::sin(radians), std::cos(radians) };

    text.SetSize(Vector2(text.GetWidth() + 2.0f, glyphSize * 2.0f)); //a clip box that just holds it
    element.SetRotation(Vector3(0.0f, 0.0f, degrees));
    text.SetPosition(plotToWorld(center, _axisTextDepth) + Vector3(up * glyphSize * _textCenterOffset, 0.0f));
    text.Draw();
}

uSize RetroFuturaGUI::IRangedMultiValue::getIndexCount() const
{
    return _maxDataCount;
}

f32 RetroFuturaGUI::IRangedMultiValue::getIndexFraction(const uSize index) const
{
    if(2 > _maxDataCount)
        return 0.0f;

    return static_cast<f32>(index) / static_cast<f32>(_maxDataCount - 1);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::IRangedMultiValue::getPlotInset() const
{
    return Vector2(0.0f);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::IRangedMultiValue::plotToWorldOffset(const Vector2& plotPoint) const
{
    const Background* track { getTrack() };

    if(!track)
        return plotPoint;

    const f32 radians { Math::DegreesToRadians(track->GetRotation()._Z) };

    return Vector2
    (
        plotPoint._X * std::cos(radians) - plotPoint._Y * std::sin(radians),
        plotPoint._X * std::sin(radians) + plotPoint._Y * std::cos(radians)
    );
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::IRangedMultiValue::plotToWorld(const Vector2& plotPoint, const f32 zOffset) const
{
    const Background* track { getTrack() };

    if(!track)
        return Vector3(plotPoint, zOffset);

    return track->GetPosition() + Vector3(plotToWorldOffset(plotPoint), zOffset);
}

std::string RetroFuturaGUI::IRangedMultiValue::formatRangeNumber(const f64 value, const u32 decimals) const
{
    if(isWholeNumberType())
    {
        const f64 rounded { std::round(value) };

        if(_hexNumbers)
        {
            //The value's bits in the data's width, as getDataValueAsString shows them: -1 in an i8 is 0xFF.
            const u32 bits { PrimitiveTypeID::Int8 == _valueType || PrimitiveTypeID::UInt8 == _valueType || PrimitiveTypeID::Bool == _valueType ? 8u
                : PrimitiveTypeID::Int16 == _valueType || PrimitiveTypeID::UInt16 == _valueType ? 16u
                : PrimitiveTypeID::Int32 == _valueType || PrimitiveTypeID::UInt32 == _valueType ? 32u : 64u };
            const u64
                mask { 64u == bits ? (std::numeric_limits<u64>::max)() : (u64 { 1 } << bits) - 1 },
                pattern { 0.0 > rounded ? static_cast<u64>(saturatingCast<i64>(rounded)) : saturatingCast<u64>(rounded) };

            return std::format("0x{:X}", pattern & mask);
        }

        return 0.0 > rounded ? std::format("{}", saturatingCast<i64>(rounded)) : std::format("{}", saturatingCast<u64>(rounded));
    }

    const f64 shown { std::abs(value) < 0.5 * std::pow(10.0, -static_cast<f64>(decimals)) ? 0.0 : value }; //a step landing just off 0 shows no "-0.0"
    return std::format("{:.{}f}", shown, decimals);
}

bool RetroFuturaGUI::IRangedMultiValue::isWholeNumberType() const
{
    return PrimitiveTypeID::Float32 != _valueType && PrimitiveTypeID::Float64 != _valueType;
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::IRangedMultiValue::halfNumberSize(DiagramAxis& axis, const std::string& number)
{
    return Vector2(axis.measureNumber(number) * 0.5f, axis._rangeNumbers.GetElement().GetGlyphSize() * 0.5f);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::IRangedMultiValue::halfTitleSize(DiagramAxis& axis)
{
    if(axis._title.GetString().empty())
        return Vector2(0.0f);

    return Vector2(axis._title.GetWidth() * 0.5f, axis._title.GetElement().GetGlyphSize() * 0.5f);
}

f32 RetroFuturaGUI::IRangedMultiValue::extentAlong(const Vector2& halfSize, const f32 degrees, const Vector2& direction)
{
    const f32 radians { Math::DegreesToRadians(degrees) };
    const Vector2
        boxX { std::cos(radians), std::sin(radians) },
        boxY { -std::sin(radians), std::cos(radians) };

    return halfSize._X * std::abs(boxX.DotProduct(direction)) + halfSize._Y * std::abs(boxY.DotProduct(direction));
}

f32 RetroFuturaGUI::IRangedMultiValue::angleOf(const Vector2& direction)
{
    return Math::RadiansToDegrees(std::atan2(direction._Y, direction._X));
}

f32 RetroFuturaGUI::IRangedMultiValue::readableAngle(const f32 degrees)
{
    //Half a degree of leeway, so a quarter turn that comes out a hair past 90 still reads from the bottom up.
    const f32 angle { std::remainder(degrees, 360.0f) };

    if(90.5f < angle)
        return angle - 180.0f;

    if(-89.5f > angle)
        return angle + 180.0f;

    return angle;
}

u32 RetroFuturaGUI::IRangedMultiValue::decimalsOf(const f64 step)
{
    for(u32 decimals { 0 }; 9 > decimals; ++decimals)
    {
        const f64 scaled { step * std::pow(10.0, static_cast<f64>(decimals)) };

        if(std::abs(scaled - std::round(scaled)) < 1e-6 * (std::max)(1.0, scaled))
            return decimals;
    }

    return 9;
}