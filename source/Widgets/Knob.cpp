#include "Knob.hpp"
#include "Window.hpp"
#include <algorithm>
#include <cmath>

RetroFuturaGUI::Knob::Knob(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
   : IRangedSingleValue(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Knob;
    _isSelectableFlag = true;
    _indicator.SetType(IndicatorType::Circle);
    _indicator.SetSize(glm::vec2(18.0f, 18.0f), ElementSizing::Percent);
}

void RetroFuturaGUI::Knob::Draw()
{
    _background.Draw();
    _border.Draw();
    drawIndicator();
}

void RetroFuturaGUI::Knob::SetSweep(const f32 degrees)
{
    _sweep = std::clamp(degrees, 1.0f, _maximumSweep);
    alignElementsToTrack();
}

f32 RetroFuturaGUI::Knob::GetSweep() const
{
    return _sweep;
}

f32 RetroFuturaGUI::Knob::GetAngle() const
{
    return (getTrackFraction() - 0.5f) * _sweep;
}

void RetroFuturaGUI::Knob::alignElementsToTrack()
{
    //Round, as big as the smaller side, whatever the orientation turned the track to
    const f32 diameter { getDiameter() };
    const glm::vec4 radii { glm::vec4(diameter * 0.5f) };
    _background.SetSize(glm::vec3(diameter, diameter, _size.z));
    _border.SetSize(glm::vec3(diameter, diameter, _size.z));
    _background.SetCornerRadii(radii);
    _border.SetCornerRadii(radii);

    //The indicator rides inside the border and the inner padding, a little off them
    const glm::vec2 indicatorSize { _indicator.GetDrawnSize() };
    const f32
        inside { std::max(diameter - 2.0f * (_border.GetWidth() + _innerPadding), 0.0f) },
        radius { std::max(0.5f * (inside - std::max(indicatorSize.x, indicatorSize.y)) * 0.85f, 0.0f) },
        radians { glm::radians(GetAngle()) };
    const glm::vec3 position { _position + glm::vec3(radius * std::sin(radians), radius * std::cos(radians), 0.02f) };
    _indicator.Place(position, glm::vec3(0.0f, 0.0f, -GetAngle())); //clockwise, so a Stroke points outward
}

void RetroFuturaGUI::Knob::applyColors(const ColorState state)
{
    _background.SetColorState(state);
    _border.SetColorState(state);
    setIndicatorColors(state);
}

void RetroFuturaGUI::Knob::interact()
{
    const PointerState pointer { readPointer() };

    //Only a press that starts on the knob takes hold of it, as on a Slider
    const bool isPressStart { pointer._LeftButtonPressed && !_wasButtonDown };
    _wasButtonDown = pointer._LeftButtonPressed;

    if(pointer._IsCaptured)
        return; //ScrollView above has taken the pointer

    //Selected by the keys or a controller, it shows as hovered. Left and Right turn it (see takeSelectionDirection)
    const bool
        isInside { pointer._HasPosition && isPointOnDisc(pointer._Position) },
        isHovering { _isEnabledFlag && (isInside || isSelected()) };

    if(isHovering)
    {
        _whileHoverAsync.EmitAsync();
        _whileHover.Emit();
    }

    if(isHovering && !_mouseEnteredFlag) //enter
    {
        _mouseEnteredFlag = true;
        _onMouseEnterAsync.EmitAsync();
        _onMouseEnter.Emit();

        if(!_isTurning)
            setColors(ColorState::Hover);
    }
    else if(!isHovering && _mouseEnteredFlag) //leave
    {
        _mouseEnteredFlag = false;
        _onMouseLeaveAsync.EmitAsync();
        _onMouseLeave.Emit();

        if(!_isTurning)
            setColors(getRestingColorState());
    }

    if(isPressStart && isHovering) //press: turns it toward the pointer at once
    {
        _isTurning = true;
        _onClickAsync.EmitAsync();
        _onClick.Emit();
        setColors(ColorState::Clicked);

        if(turnToward(pointer._Position))
        {
            _onValueChanged.Emit();
            _onValueChangedAsync.EmitAsync();
        }
    }
    else if(_isTurning && pointer._LeftButtonPressed) //held: follows the pointer, also off the knob
    {
        if(_isEnabledFlag && pointer._HasPosition && turnToward(pointer._Position))
        {
            _onValueChanged.Emit();
            _onValueChangedAsync.EmitAsync();
        }
    }
    else if(_isTurning) //release
    {
        _isTurning = false;
        _onReleaseAsync.EmitAsync();
        _onRelease.Emit();
        setColors(isHovering ? ColorState::Hover : getRestingColorState());
    }

    _wasClicked = _isTurning;

    if(!isHovering)
    {
        _wheelRest = 0.0f;
        return;
    }

    turnByWheel(pointer);
}

bool RetroFuturaGUI::Knob::takeSelectionDirection(const SelectionDirection direction)
{
    if(SelectionDirection::Left != direction && SelectionDirection::Right != direction)
        return false;

    stepAlongTrack(SelectionDirection::Right == direction);
    return true;
}

bool RetroFuturaGUI::Knob::turnToward(const glm::vec2& point)
{
    const glm::vec2 offset { point - glm::vec2(_position) };
    const f32 diameter { getDiameter() };

    if(_deadZone * diameter * 0.5f > glm::length(offset))
        return false;

    //Clockwise from the top, so the middle of the sweep is straight up
    const f32
        angle { glm::degrees(std::atan2(offset.x, offset.y)) },
        current { getTrackFraction() };
    f32 trackFraction { angle / _sweep + 0.5f };

    if(0.0f > trackFraction || 1.0f < trackFraction)
        trackFraction = 0.5f < current ? 1.0f : 0.0f; //in the gap. The end it is nearer, so a turn past it doesn't jump to the other

    if(trackFraction == current)
        return false;

    setValueFromTrackFraction(trackFraction);
    return getTrackFraction() != current;
}

void RetroFuturaGUI::Knob::turnByWheel(const PointerState& pointer)
{
    if(!_isEnabledFlag)
        return;

    if(0.0f == pointer._Wheel.y)
        return;

    //A touchpad scrolls in parts of a notch, which add up to whole steps
    _wheelRest += pointer._Wheel.y;
    Window::TakeWheel(_parentWindow, WheelParts::Vertical);

    while(1.0f <= std::abs(_wheelRest))
    {
        const bool isUp { 0.0f < _wheelRest };
        _wheelRest += isUp ? -1.0f : 1.0f;
        StepValue(isUp, true);
    }
}

f32 RetroFuturaGUI::Knob::getDiameter() const
{
    return std::min(_size.x, _size.y);
}

bool RetroFuturaGUI::Knob::isPointOnDisc(const glm::vec2& point) const
{
    return getDiameter() * 0.5f >= glm::length(point - glm::vec2(_position));
}