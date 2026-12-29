#include "CheckBox.hpp"
#include "Surface.hpp"
#include "IncludeHelper.hpp"
#include "ResourceManager.hpp"
#include "PlatformBridge.hpp"
#include <algorithm>
#include <memory>


RetroFuturaGUI::CheckBox::CheckBox(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::CheckBox;
    _isSelectableFlag = true;
    _inheritFill = std::make_unique<Plane>(projection);
    useTransitions({ _inheritFill.get() });
    _background.SetTransitionSettings(&_transitionSettings);
    _border.SetTransitionSettings(&_transitionSettings);
    useBorderGap(&_background, &_border);
    useFlavors(&_background, &_border, nullptr);
    useSubPartFlavors(_checkmark, StylePart::Checkmark);
    _checkmark.SetColorState(_colorState); //colored from the start, so its flavors and Aesthetic show before the first hover
    _border.SetBuiltInColors(styleKey(), std::array { Vector4(1.0f, 0.35f, 0.35f, 1.0f) }, ColorState::Invalid); //inheriting a value it has no reference to
}

void RetroFuturaGUI::CheckBox::Draw()
{
    if(!_inheritFill)
        return;

    _background.Draw();
    _border.Draw();

    if(_useInheritValue && _inheritValue)
        _inheritFill->Draw();

    if(!_isChecked)
        return;

    _checkmark.Draw();
}

void RetroFuturaGUI::CheckBox::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    _background.SetSize(getShapeSize());
    _border.SetSize(getShapeSize());
    SetInnerPadding(_innerPadding);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::CheckBox::getShapeSize() const
{
    return Vector2(std::min(_size._X, _size._Y));
}

void RetroFuturaGUI::CheckBox::applyPosition(const Vector3& position)
{
    if(!_inheritFill)
        return;

    IWidget::applyPosition(position);
    _background.SetPosition(position);
    _border.SetPosition(position + Vector3(0.0f, 0.0f, 0.01f));
    _inheritFill->SetPosition(position + Vector3(0.0f, 0.0f, 0.02f));
    _checkmark.SetPosition(position + Vector3(0.0f, 0.0f, 0.03f));
}

void RetroFuturaGUI::CheckBox::Toggle(const bool emitSignal)
{
    if(!_isEnabledFlag)
        return;

    SetValue(!GetValue(), emitSignal);
}

void RetroFuturaGUI::CheckBox::SetValue(const bool value, const bool emitSignal)
{
    bool valueCahnged { false };

    if(_useInheritValue)
    {
        if(!_inheritValue)
            return;

        valueCahnged = *_inheritValue != value;
        *_inheritValue = value;
    }
    else
    {
        valueCahnged = _isChecked != value;
        _isChecked = value;
    }

    if(!emitSignal)
        return;

    _onSetValueAsync.EmitAsync();
    _onSetValue.Emit();

    if(!valueCahnged)
        return;

    _onValueChanged.Emit();
    _onValueChangedAsync.EmitAsync();
}

void RetroFuturaGUI::CheckBox::Connect_OnValueChanged(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onValueChangedAsync.Connect(slot);
    else
        _onValueChanged.Connect(slot);
}

void RetroFuturaGUI::CheckBox::Disconnect_OnValueChanged(const typename Signal<>::Slot& slot)
{
    _onValueChanged.Disconnect(slot);
    _onValueChangedAsync.Disconnect(slot);
}

void RetroFuturaGUI::CheckBox::SetInheritValueReference(bool* ref)
{
    _inheritValue = ref;
    SetInvalid(_useInheritValue && !_inheritValue);
}

bool* RetroFuturaGUI::CheckBox::GetInheritValueReference() const
{
    return _inheritValue;
}

bool RetroFuturaGUI::CheckBox::GetValue() const
{
    if(_useInheritValue)
    {
        if(!_inheritValue)
            return false;
        else
            return *_inheritValue;
    }

    return _isChecked;
}

void RetroFuturaGUI::CheckBox::updateInheritFillShape()
{
    if(!_inheritFill)
        return;

    _inheritFill->SetCornerRadii(_background.GetCornerRadii());
    _inheritFill->SetCutCorners(_background.GetCutCorners());
}

void RetroFuturaGUI::CheckBox::SetInheritColors(std::span<const Vector4> colors, const ColorState state)
{
    if(ColorState::Selected == state || ColorState::Invalid == state)
        return; //the inherit fill keeps colors for Enabled, Disabled, Clicked and Hover only

    _inheritFillColorState = state;

    switch(state)
    {
        case ColorState::Enabled:
            _inheritFillColorsEnabled.assign(colors.begin(), colors.end());
        break;
        case ColorState::Clicked:
            _inheritFillColorsClicked.assign(colors.begin(), colors.end());
        break;
        case ColorState::Hover:
            _inheritFillColorsHover.assign(colors.begin(), colors.end());
        break;
        default: //disabled
            _inheritFillColorsDisabled.assign(colors.begin(), colors.end());
    }

    setInheritFillColors();
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::CheckBox::GetInheritColors(const ColorState state) const
{
    switch(state)
    {
        case ColorState::Enabled:
            return _inheritFillColorsEnabled;
        case ColorState::Clicked:
            return _inheritFillColorsClicked;
        case ColorState::Hover:
            return _inheritFillColorsHover;
        default: //Disabled
            return _inheritFillColorsDisabled;
    }
}

void RetroFuturaGUI::CheckBox::SetInheritGradientOffset(const f32 gradientOffset)
{
    if(!_inheritFill)
        return;

    _inheritFill->SetGradientOffset(gradientOffset);
}

f32 RetroFuturaGUI::CheckBox::GetInheritGradientOffset() const
{
    if(!_inheritFill)
        return ShaderLayers::DefaultGradientOffset;

    return _inheritFill->GetGradientOffset();
}

void RetroFuturaGUI::CheckBox::SetInheritGradientAnimationSpeed(const f32 animationSpeed)
{
    if(!_inheritFill)
        return;

    _inheritFill->SetRasterAnimationSpeed(animationSpeed);
}

f32 RetroFuturaGUI::CheckBox::GetInheritGradientAnimationSpeed() const
{
    if(!_inheritFill)
        return ShaderLayers::DefaultGradientAnimationSpeed;

    return _inheritFill->GetGradientAnimationSpeed();
}

void RetroFuturaGUI::CheckBox::SetInheritGradientDegree(const f32 degree)
{
    if(!_inheritFill)
        return;

    _inheritFill->SetGradientDegree(degree);
}

f32 RetroFuturaGUI::CheckBox::GetInheritGradientDegree() const
{
    if(!_inheritFill)
        return ShaderLayers::DefaultGradientDegree;

    return _inheritFill->GetGradientDegree();
}

void RetroFuturaGUI::CheckBox::SetInheritGradientRotationSpeed(const f32 rotationSpeed)
{
    if(!_inheritFill)
        return;

    _inheritFill->SetGradientRotationSpeed(rotationSpeed);
}

f32 RetroFuturaGUI::CheckBox::GetInheritGradientRotationSpeed() const
{
    if(!_inheritFill)
        return ShaderLayers::DefaultGradientRotationSpeed;

    return _inheritFill->GetGradientRotationSpeed();
}

void RetroFuturaGUI::CheckBox::applyColors(const ColorState state)
{
    _checkmark.SetColorState(state);
    _inheritFillColorState = state;
    _background.SetColorState(state);
    _border.SetColorState(state);
    setInheritFillColors();
}

void RetroFuturaGUI::CheckBox::setInheritFillColors()
{
    if(!_inheritFill)
        return;

    switch(_inheritFillColorState)
    {
        case ColorState::Enabled:
            _inheritFill->SetColors(_inheritFillColorsEnabled);
        break;
        case ColorState::Clicked:
            _inheritFill->SetColors(_inheritFillColorsClicked);
        break;
        case ColorState::Hover:
            _inheritFill->SetColors(_inheritFillColorsHover);
        break;
        default: //Disabled
            _inheritFill->SetColors(_inheritFillColorsDisabled);
    }
}

void RetroFuturaGUI::CheckBox::interact()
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
        _isChecked = !_isChecked;
        _onValueChangedAsync.EmitAsync();
        _onValueChanged.Emit();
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

void RetroFuturaGUI::CheckBox::EnableInheritedValue(const bool enable)
{
    _useInheritValue = enable;
    SetInvalid(_useInheritValue && !_inheritValue); //there's no value to show until it has a reference
}

bool RetroFuturaGUI::CheckBox::IsInheritedValueEnabled() const
{
    return _useInheritValue;
}

void RetroFuturaGUI::CheckBox::SetInnerPadding(const f32 pixels)
{
    if(!_inheritFill)
        return;

    _innerPadding = pixels;
    Vector2 size { getShapeSize() - Vector2(_border.GetWidth() * 2.0f) };

    _inheritFill->SetSize(size);
    size -= Vector2(_innerPadding * 2.0f);
    _checkmark.SetSize(size);
}

f32 RetroFuturaGUI::CheckBox::GetInnerPadding() const
{
    return _innerPadding;
}

RetroFuturaGUI::Icon& RetroFuturaGUI::CheckBox::GetCheckmark()
{
    return _checkmark;
}

const RetroFuturaGUI::Icon& RetroFuturaGUI::CheckBox::GetCheckmark() const
{
    return _checkmark;
}

RetroFuturaGUI::Background& RetroFuturaGUI::CheckBox::GetBackground()
{
    return _background;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::CheckBox::GetBackground() const
{
    return _background;
}

RetroFuturaGUI::Border& RetroFuturaGUI::CheckBox::GetBorder()
{
    return _border;
}

const RetroFuturaGUI::Border& RetroFuturaGUI::CheckBox::GetBorder() const
{
    return _border;
}