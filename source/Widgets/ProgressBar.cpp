#include "ProgressBar.hpp"
#include "Surface.hpp"
#include "Input.hpp"
#include "PlatformBridge.hpp"
#include <memory>


RetroFuturaGUI::ProgressBar::ProgressBar(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
   : IRangedSingleValue(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::ProgressBar;
}

void  RetroFuturaGUI::ProgressBar::Draw()
{
    _background.Draw();
    _border.Draw();

    drawIndicator(); //first so the graph doesn't cover it. Both lie at the same depth
    drawGraph();
}

void RetroFuturaGUI::ProgressBar::applyColors(const ColorState state)
{
    _background.SetColorState(state);
    _border.SetColorState(state);
}

bool RetroFuturaGUI::ProgressBar::isInsideGraph(const Vector2& mousePos)
{
    return isPointInsideRect(mousePos, Vector3(_graph.GetSize(), 0.0f), _graph.GetPosition(), _graph.GetRotation());
}

void RetroFuturaGUI::ProgressBar::interact()
{
    const PointerState pointer { readPointer() };

    if(pointer._IsCaptured)
        return; //ScrollView above has taken the pointer

    Vector2 mousePos { pointer._Position };
    bool
        isMouseButtonPressed { pointer._LeftButtonPressed },
        isMouseInside { pointer._HasPosition && isPointInsideRect(mousePos, _size, _position, Vector3(0.0f)) },
        isMouseInsideGraph { isInsideGraph(mousePos) };

    //Followed before the pointer is checked, so a press carried in from elsewhere is no click here!
    const PressEdges press { followPress(isMouseButtonPressed) };

    if(!_isEnabledFlag || !isMouseInside) //no action and mouse leave
    {
        if(press._IsRelease)
            _pressStartedInside = false; //let go elsewhere, so there is no release here

        if(_mouseEnteredFlag)
        {
            _mouseEnteredFlag = false;
            _onMouseLeaveAsync.EmitAsync();
            _onMouseLeave.Emit();
            setColors(getRestingColorState());
            setGraphColors(ColorState::Enabled);
        }

        return;
    }

    bool isHovering = _isEnabledFlag && isMouseInside;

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

        if(isMouseInsideGraph)
            setGraphColors(ColorState::Hover);
    }

    if (press._IsStart) //click
    {
        _pressStartedInside = true;
        _onClickAsync.EmitAsync();
        _onClick.Emit();
        setColors(ColorState::Clicked);
        setGraphColors(ColorState::Clicked);
    }
    else if(press._IsRelease && _pressStartedInside) //release
    {
        _pressStartedInside = false;
        _onReleaseAsync.EmitAsync();
        _onRelease.Emit();

        if(isHovering)
        {
            setColors(ColorState::Hover);

            if(isMouseInsideGraph)
                setGraphColors(ColorState::Hover);
        }
        else
        {
            setColors(getRestingColorState());

            if(isMouseInsideGraph)
                setGraphColors(ColorState::Enabled);
        }
    }

}