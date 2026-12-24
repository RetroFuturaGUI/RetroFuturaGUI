#include "Button.hpp"
#include "Surface.hpp"
#include "Parts/Border.hpp"
#include "PlatformBridge.hpp"
#include "ResourceManager.hpp"
#include <algorithm>
#include <cmath>


RetroFuturaGUI::Button::Button(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
   : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Button;
    _isSelectableFlag = true;
    _text.SetTransitionSettings(&_transitionSettings);
    _background.SetTransitionSettings(&_transitionSettings);
    _border.SetTransitionSettings(&_transitionSettings);
    useBorderGap(&_background, &_border);
    useFlavors(&_background, &_border, &_text);
    useSubPartFlavors(_icon, StylePart::Icon);
}

void RetroFuturaGUI::Button::Draw()
{
    _background.Draw();
    _border.Draw();
    _text.Draw();
    _icon.Draw();
}

void RetroFuturaGUI::Button::applySize(const Vector3& size)
{
    IWidget::applySize(size);

    _background.SetSize(size.GetXY());
    _border.SetSize(size.GetXY());

    _text.SetSize(glm::vec2(size._X, size._Y));
    _text.SetPosition(_position + glm::vec3(0.0f, 0.0f, 0.02f));
    placeIcon();
}

void RetroFuturaGUI::Button::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);

    _background.SetPosition(position);
    _border.SetPosition(position + glm::vec3(0.0f, 0.0f, 0.01f));
    _text.SetPosition(position + glm::vec3(0.0f, 0.0f, 0.02f));
    _icon.SetPosition(position + glm::vec3(0.0f, 0.0f, 0.03f));
}

void RetroFuturaGUI::Button::SetIconPath(std::string_view iconPath)
{
    _icon.SetSvg(iconPath.empty() ? nullptr : ResourceManager::CreateSvgTexture(iconPath, &_projection));
    _icon.SetColorState(_colorState); //colored whole from the start, whether its colors are its own or its flavors'
    placeIcon();
}

void RetroFuturaGUI::Button::SetIconScale(const f32 scale)
{
    _iconScale = std::clamp(scale, 0.0f, 1.0f);
    placeIcon();
}

f32 RetroFuturaGUI::Button::GetIconScale() const
{
    return _iconScale;
}

RetroFuturaGUI::Icon& RetroFuturaGUI::Button::GetIcon()
{
    return _icon;
}

const RetroFuturaGUI::Icon& RetroFuturaGUI::Button::GetIcon() const
{
    return _icon;
}

void RetroFuturaGUI::Button::placeIcon()
{
    if(!_icon.HasSvg())
        return;

    //As large as its share of the shorter side allows, the drawing's aspect ratio kept.
    const f32
        aspectRatio { std::max(_icon.GetAspectRatio(), 0.001f) },
        side { std::min(_size._X, _size._Y) * _iconScale };
    const glm::vec2 size { 1.0f <= aspectRatio ? glm::vec2(side, side / aspectRatio) : glm::vec2(side * aspectRatio, side) };

    _icon.SetSize(size);
    _icon.SetPosition(_position + glm::vec3(0.0f, 0.0f, 0.03f));
    _icon.Rasterize(glm::max(glm::i32vec2(glm::ceil(size * 2.0f)), glm::i32vec2(1))); //twice the size, so it stays sharp when the button tilts toward the eye.
}

f32 RetroFuturaGUI::Button::getShapeSkew() const
{
    return _background.GetSkew();
}

void RetroFuturaGUI::Button::interact()
{
    const PointerState pointer { readPointer() };

    if(pointer._IsCaptured)
        return; //ScrollView above has taken the pointer

    glm::vec2 mousePos { pointer._Position };
    bool 
        isMouseButtonPressed { pointer._LeftButtonPressed },
        isMouseInside { pointer._HasPosition && isPointInside(mousePos) };
    
    const bool //drop presses that started outside and were released inside this widget. A release outside ends the press without triggering OnRelease
        isPressStart { isMouseButtonPressed && !_wasClicked },
        isRelease { !isMouseButtonPressed && _wasClicked };
    _wasClicked = isMouseButtonPressed;

    //Selected by the keys or a controller, it shows as hovered, and their confirm button clicks it
    const bool hasSelection { isSelected() };
    const SelectionPress selectionPress { readSelectionPress() };

    if(!_isEnabledFlag || (!isMouseInside && !hasSelection)) //no action and mouse leave
    {
        if(isRelease || selectionPress._IsRelease)
            _pressStartedInside = false;

        if(_mouseEnteredFlag)
        {
            _mouseEnteredFlag = false;
            _onMouseLeaveAsync.EmitAsync();
            _onMouseLeave.Emit();
        setColors(getRestingColorState());
        }

        return;
    }
    
    bool isHovering = _isEnabledFlag && (isMouseInside || hasSelection);
    if(isHovering) // hover
    {
        if(isMouseInside)
            requestCursorIcon(PlatformBridge::CursorIcon::Hand);

        _whileHoverAsync.EmitAsync();
        _whileHover.Emit();
    }

    if (isHovering && !_mouseLeftFlag && !_mouseEnteredFlag) //enter
    {
        _mouseEnteredFlag = true;
        _onMouseEnterAsync.EmitAsync();
        _onMouseEnter.Emit();
        setColors(ColorState::Hover);
    }

    if(isPressStart || selectionPress._IsStart) //click
    {
        _pressStartedInside = true;
        _onClickAsync.EmitAsync();
        _onClick.Emit();
        setColors(ColorState::Clicked);
    }
    else if((isRelease || selectionPress._IsRelease) && _pressStartedInside) //release
    {
        _pressStartedInside = false;
        _onReleaseAsync.EmitAsync();
        _onRelease.Emit();

        if(isHovering)
            setColors(ColorState::Hover);
        else
            setColors(getRestingColorState());
    }
}

void RetroFuturaGUI::Button::applyColors(const ColorState state)
{
    _background.SetColorState(state);
    _border.SetColorState(state);
    _text.SetColorState(state);
    _icon.SetColorState(state);
}

RetroFuturaGUI::Background& RetroFuturaGUI::Button::GetBackground()
{
    return _background;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::Button::GetBackground() const
{
    return _background;
}

RetroFuturaGUI::Border& RetroFuturaGUI::Button::GetBorder()
{
    return _border;
}

const RetroFuturaGUI::Border& RetroFuturaGUI::Button::GetBorder() const
{
    return _border;
}

RetroFuturaGUI::WidgetText& RetroFuturaGUI::Button::GetText()
{
    return _text;
}

const RetroFuturaGUI::WidgetText& RetroFuturaGUI::Button::GetText() const
{
    return _text;
}