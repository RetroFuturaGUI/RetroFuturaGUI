#include "Slider.hpp"
#include "Surface.hpp"
#include "IWidget.hpp"
#include "Input.hpp"
#include "PlatformBridge.hpp"
#include <memory>


RetroFuturaGUI::Slider::Slider(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
   : IRangedSingleValue(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Slider;
    _isSelectableFlag = true;
}

void  RetroFuturaGUI::Slider::Draw()
{
    _background.Draw();
    _border.Draw();

    drawIndicator();
    drawGraph();
}

void RetroFuturaGUI::Slider::applyColors(const ColorState state)
{
    _background.SetColorState(state);
    _border.SetColorState(state);
}

bool RetroFuturaGUI::Slider::isInsideIndicator(const glm::vec2& mousePos)
{
    return isPointInsideRect(mousePos, glm::vec3(_indicator.GetDrawnSize(), 0.0f), _indicator.GetPosition(), _indicator.GetRotation());
}

bool RetroFuturaGUI::Slider::takeSelectionDirection(const SelectionDirection direction)
{
    //Along the track a step of the value, also at its end, so the selection only leaves across it. A vertical track ends at the top
    const bool isHorizontal { Orientation::Horizontal == GetOrientation() };
    const SelectionDirection
        towardEnd { isHorizontal ? SelectionDirection::Right : SelectionDirection::Up },
        towardStart { isHorizontal ? SelectionDirection::Left : SelectionDirection::Down };

    if(towardEnd != direction && towardStart != direction)
        return false;

    stepAlongTrack(towardEnd == direction);
    return true;
}

void RetroFuturaGUI::Slider::interact()
{
    const PointerState pointer { readPointer() };

    //Only a press that starts over the slider takes hold of it. One carried in, a drag of another slider's for instance, belongs
    //to where it started. Followed every frame, so it is known wherever the pointer was
    const bool isPressStart { pointer._LeftButtonPressed && !_wasButtonDown };
    _wasButtonDown = pointer._LeftButtonPressed;

    if(pointer._IsCaptured)
        return; //ScrollView above has taken the pointer

    glm::vec2 mousePos { pointer._Position };
    bool
        isMouseButtonPressed { pointer._LeftButtonPressed },
        isMouseInside { pointer._HasPosition && isPointInsideRect(mousePos, _size, _position, glm::vec3(0.0f)) },
        isMouseInsideIndicator { pointer._HasPosition && isPointInsideRect(mousePos, glm::vec3(_indicator.GetDrawnSize(), 0.0f), _indicator.GetPosition(), _indicator.GetRotation()) };
    const bool
        isDragHeld { _isEnabledFlag && _isDraggingIndicator && pointer._HasPosition },
        hasSelection { isSelected() }; //shown as hovered. The directions along it step the value, see takeSelectionDirection

    if(!isDragHeld && (!_isEnabledFlag || (!isMouseInside && !hasSelection))) //no action and mouse leave
    {
        if(_mouseEnteredFlag)
        {
            _mouseEnteredFlag = false;
            _onMouseLeaveAsync.EmitAsync();
            _onMouseLeave.Emit();
            setColors(getRestingColorState());
            setIndicatorColors(ColorState::Enabled);
        }

        //The release still belongs to this slider when the mouse button is pressed and the course left the scrollbar
        if(_wasClicked && !isMouseButtonPressed)
        {
            _wasClicked = false;
            _isDraggingIndicator = false;
            _onReleaseAsync.EmitAsync();
            _onRelease.Emit();
        }

        return;
    }

    bool isHovering = _isEnabledFlag && (isMouseInside || hasSelection);

    if(isHovering) // hover
    {
        _whileHoverAsync.EmitAsync();
        _whileHover.Emit();
    }

    if (isHovering && !_mouseLeftFlag && !_mouseEnteredFlag) //enter
    {
        _mouseEnteredFlag = true;
        _onMouseEnterAsync.EmitAsync();
        _onMouseEnter.Emit();
        setColors(ColorState::Hover);

        if(isMouseInsideIndicator)
            setIndicatorColors(ColorState::Hover);
    }

    if (isPressStart && !_wasClicked) //click
    {
        _onClickAsync.EmitAsync();
        _onClick.Emit();
        setColors(ColorState::Clicked);

        if(isMouseInsideIndicator)
        {
            setIndicatorColors(ColorState::Clicked);
            _isDraggingIndicator = true;
        }
        else
        {
            //Every click inside the track that misses the indicator now jumps the value - the buttons
            //that used to be excluded here live outside the slider, in their own cells
            setValueFromMousePosition(mousePos);
            _onValueChanged.Emit();
            _onValueChangedAsync.EmitAsync();
        }

        _previousIndicatorPosition = mousePos;
    }
    else if(isMouseButtonPressed && _wasClicked) //held (drag)
    {
        if(_isDraggingIndicator // consider indicator might be rotated
            && (_previousIndicatorPosition.x != mousePos.x || _previousIndicatorPosition.y != mousePos.y))
        {
            setValueFromMousePosition(mousePos);
            _previousIndicatorPosition = mousePos;
            _onValueChanged.Emit();
            _onValueChangedAsync.EmitAsync();
        }
    }
    else if(!isMouseButtonPressed && _wasClicked) //release
    {
        _onReleaseAsync.EmitAsync();
        _onRelease.Emit();
        _isDraggingIndicator = false;

        if(isHovering)
        {
            setColors(ColorState::Hover);

            if(isMouseInsideIndicator)
                setIndicatorColors(ColorState::Hover);
        }
        else
        {
            setColors(getRestingColorState());

            if(isMouseInsideIndicator)
                setIndicatorColors(ColorState::Enabled);
        }
    }

    _wasClicked = isMouseButtonPressed && (_wasClicked || isPressStart); //held since a press of its own
}