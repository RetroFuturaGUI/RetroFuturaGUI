#include "RadioButton.hpp"
#include "Surface.hpp"
#include "RadioButtonGroup.hpp"
#include "IncludeHelper.hpp"
#include "PlatformBridge.hpp"
#include <algorithm>
#include <memory>
#include <string>


RetroFuturaGUI::RadioButton::RadioButton(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow, RadioButtonGroup* parentGroup)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow),
      _label(std::string(name) + "Label", projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::RadioButton;
    _isSelectableFlag = true;
    _indicator = std::make_unique<Plane>(projection);
    useTransitions({ _indicator.get() });
    _background.SetTransitionSettings(&_transitionSettings);
    _border.SetTransitionSettings(&_transitionSettings);
    useBorderGap(&_background, &_border);
    useFlavors(&_background, &_border, nullptr);
    _parentGroup = parentGroup;
    setIndicatorColors();
}

void RetroFuturaGUI::RadioButton::Draw()
{
    if(!_indicator)
        return;

    _background.Draw();
    _border.Draw();

    if(!_isChecked)
        return;

    _indicator->Draw();
}

void RetroFuturaGUI::RadioButton::applySize(const Vector3& size)
{
    IWidget::applySize(size);

    //Round unless a style or a setter says otherwise
    const Vector4 radii { getShapeSize()._X * 0.5f };
    _background.SetBuiltInCornerRadii(styleKey(), radii);
    _border.SetBuiltInCornerRadii(styleKey(), radii);
    _background.SetSize(getShapeSize());
    _border.SetSize(getShapeSize());
    SetIndicatorPadding(_indicatorPadding);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::RadioButton::getShapeSize() const
{
    return Vector2(std::min(_size._X, _size._Y));
}

void RetroFuturaGUI::RadioButton::applyPosition(const Vector3& position)
{
    if(!_indicator)
        return;

    IWidget::applyPosition(position);

    _background.SetPosition(position);
    _border.SetPosition(position + Vector3(0.0f, 0.0f, 0.01f));
    _indicator->SetPosition(position + Vector3(0.0f, 0.0f, 0.02f));
}

void RetroFuturaGUI::RadioButton::SetValue(const bool value, const bool emitSignal)
{
    bool valueCahnged { _isChecked != value };
    _isChecked = value;
    
    if(_isChecked && _parentGroup)
        _parentGroup->DeselectOthers(this);

    if(!emitSignal)
        return;

    _onSetValueAsync.EmitAsync();
    _onSetValue.Emit();

    if(!valueCahnged)
        return;

    _onValueChanged.Emit();
    _onValueChangedAsync.Emit();
}

bool RetroFuturaGUI::RadioButton::GetValue() const
{
    return _isChecked;
}

void RetroFuturaGUI::RadioButton::SetIndicatorColors(std::span<const Vector4> colors, const ColorState state)
{
    if(ColorState::Selected == state || ColorState::Invalid == state)
        return;

    _indicatorColorState = state;

    switch(state)
    {
        case ColorState::Enabled:
            _indicatorColorsEnabled.assign(colors.begin(), colors.end());
        break;
        case ColorState::Clicked:
            _indicatorColorsClicked.assign(colors.begin(), colors.end());
        break;
        case ColorState::Hover:
            _indicatorColorsHover.assign(colors.begin(), colors.end());
        break;
        default: //disabled
            _indicatorColorsDisabled.assign(colors.begin(), colors.end());
    }

    setIndicatorColors();
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::RadioButton::GetIndicatorColors(const ColorState state) const
{
    switch(state)
    {
        case ColorState::Enabled:
            return _indicatorColorsEnabled;
        case ColorState::Clicked:
            return _indicatorColorsClicked;
        case ColorState::Hover:
            return _indicatorColorsHover;
        default: //Disabled
            return _indicatorColorsDisabled;
    }
}
        
void RetroFuturaGUI::RadioButton::updateIndicatorShape()
{
    if(!_indicator)
        return;

    _indicator->SetCornerRadii(_background.GetCornerRadii() - _border.GetWidth() - _indicatorPadding);
    _indicator->SetCutCorners(_background.GetCutCorners());
}

void RetroFuturaGUI::RadioButton::SetIndicatorGradientOffset(const f32 gradientOffset)
{
    if(!_indicator)
        return;

    _indicator->SetGradientOffset(gradientOffset);
}

f32 RetroFuturaGUI::RadioButton::GetIndicatorGradientOffset() const
{
    if(!_indicator)
        return ShaderLayers::DefaultGradientOffset;

    return _indicator->GetGradientOffset();
}

void RetroFuturaGUI::RadioButton::SetIndicatorGradientAnimationSpeed(const f32 animationSpeed)
{
    if(!_indicator)
        return;

    _indicator->SetRasterAnimationSpeed(animationSpeed);
}

f32 RetroFuturaGUI::RadioButton::GetIndicatorGradientAnimationSpeed() const
{
    if(!_indicator)
        return ShaderLayers::DefaultGradientAnimationSpeed;

    return _indicator->GetGradientAnimationSpeed();
}

void RetroFuturaGUI::RadioButton::SetIndicatorGradientDegree(const f32 degree)
{
    if(!_indicator)
        return;

    _indicator->SetGradientDegree(degree);
}

f32 RetroFuturaGUI::RadioButton::GetIndicatorGradientDegree() const
{
    if(!_indicator)
        return ShaderLayers::DefaultGradientDegree;

    return _indicator->GetGradientDegree();
}

void RetroFuturaGUI::RadioButton::SetIndicatorGradientRotationSpeed(const f32 rotationSpeed)
{
    if(!_indicator)
        return;

    _indicator->SetGradientRotationSpeed(rotationSpeed);
}

f32 RetroFuturaGUI::RadioButton::GetIndicatorGradientRotationSpeed() const
{
    if(!_indicator)
        return ShaderLayers::DefaultGradientRotationSpeed;

    return _indicator->GetGradientRotationSpeed();
}

void RetroFuturaGUI::RadioButton::applyColors(const ColorState state)
{
    _indicatorColorState = state;
    _background.SetColorState(state);
    _border.SetColorState(state);
    setIndicatorColors();
}

void RetroFuturaGUI::RadioButton::setIndicatorColors()
{
    if(!_indicator)
        return;

    switch(_indicatorColorState)
    {
        case ColorState::Enabled:
            _indicator->SetColors(_indicatorColorsEnabled);
        break;
        case ColorState::Clicked:
            _indicator->SetColors(_indicatorColorsClicked);
        break;
        case ColorState::Hover:
            _indicator->SetColors(_indicatorColorsHover);
        break;
        default: //Disabled
            _indicator->SetColors(_indicatorColorsDisabled);
    }
}

void RetroFuturaGUI::RadioButton::interact()
{
    const PointerState pointer { readPointer() };

    if(pointer._IsCaptured)
        return; //ScrollView above has taken the pointer

    Vector2 mousePos { pointer._Position };
    bool
        isMouseButtonPressed { pointer._LeftButtonPressed },
        isMouseInside { pointer._HasPosition && isPointInside(mousePos) };

    //Followed before the pointer is checked, so a press carried in from elsewhere is no click here!
    const PressEdges press { followPress(isMouseButtonPressed) };

    //Selected by the keys or a controller, it shows as hovered, and their confirm button clicks it
    const bool hasSelection { isSelected() };
    const SelectionPress selectionPress { readSelectionPress() };

    if(!_isEnabledFlag || (!isMouseInside && !hasSelection)) //no action and mouse leave
    {
        if(press._IsRelease || selectionPress._IsRelease)
            _pressStartedInside = false; //let go elsewhere, so there is no release here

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

    if (press._IsStart || selectionPress._IsStart) //click
    {
        _pressStartedInside = true;
        _onClickAsync.EmitAsync();
        _onClick.Emit();

        if(!_isChecked)
            SetValue(!_isChecked, true);

        setColors(ColorState::Clicked);
    }
    else if((press._IsRelease || selectionPress._IsRelease) && _pressStartedInside) //release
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

void RetroFuturaGUI::RadioButton::SetIndicatorPadding(const f32 pixels)
{
    if(!_indicator)
        return;

    _indicatorPadding = pixels;
    _indicator->SetSize(getShapeSize() - Vector2((_border.GetWidth() + _indicatorPadding) * 2.0f));
    updateIndicatorShape();
}

f32 RetroFuturaGUI::RadioButton::GetIndicatorPadding() const
{
    return _indicatorPadding;
}

void RetroFuturaGUI::RadioButton::SetParentGroup(RadioButtonGroup* parentGroup)
{
    _parentGroup = parentGroup;
}

RetroFuturaGUI::RadioButtonGroup* RetroFuturaGUI::RadioButton::GetParentGroup() const
{
    return _parentGroup;
}

RetroFuturaGUI::Background& RetroFuturaGUI::RadioButton::GetBackground()
{
    return _background;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::RadioButton::GetBackground() const
{
    return _background;
}

RetroFuturaGUI::Label& RetroFuturaGUI::RadioButton::GetLabel()
{
    return _label;
}

const RetroFuturaGUI::Label& RetroFuturaGUI::RadioButton::GetLabel() const
{
    return _label;
}

RetroFuturaGUI::Border& RetroFuturaGUI::RadioButton::GetBorder()
{
    return _border;
}

const RetroFuturaGUI::Border& RetroFuturaGUI::RadioButton::GetBorder() const
{
    return _border;
}