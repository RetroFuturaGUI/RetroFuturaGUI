#include "ColorPicker.hpp"
#include "Surface.hpp"
#include "IWidget.hpp"
#include "IncludeHelper.hpp"
#include "Math.hpp"
#include <cmath>
#include <memory>
#include <algorithm>

RetroFuturaGUI::ColorPicker::ColorPicker(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::ColorPicker;
    _isSelectableFlag = true;
    useFlavors(nullptr, &_border, nullptr);
    useSubPartFlavors(_indicator.GetBorder(), StylePart::IndicatorBorder);
    _colorPickerBackground = std::make_unique<ColorField>(projection);
    useTransitions({ _colorPickerBackground.get() });
    _border.SetTransitionSettings(&_transitionSettings);
    _indicator.SetTransitionSettings(&_transitionSettings);
    _border.SetBuiltInWidth(styleKey(), 2.0f);
    _indicator.SetDiameter(_indicatorDiameter);

    if(!_colorPickerBackground)
        return;

    _colorPickerBackground->SetShape(ColorFieldShape::Circle);
    updateColor(false);
}

void RetroFuturaGUI::ColorPicker::Draw()
{
    if(!_colorPickerBackground)
        return;

    _colorPickerBackground->SetBrightness(_brightness);
    _colorPickerBackground->Draw();
    _border.Draw();
    _indicator.Draw();
}

void RetroFuturaGUI::ColorPicker::applySize(const Vector3& size)
{
    IWidget::applySize(size);

    if(!_colorPickerBackground)
        return;

    const bool isCircle { _colorPickerType == ColorPickerType::Circle };
    const Vector2 fieldSize { isCircle ? Vector2(std::min(_size._X, _size._Y)) : _size.GetXY() };
    _border.SetSize(fieldSize);
    _border.SetBuiltInCornerRadii(styleKey(), Vector4(isCircle ? 0.5f * fieldSize._X : 0.0f)); //0 turns rounding off for the square
    _colorPickerBackground->SetSize(fieldSize - 2.0f); //1 px in from the border's outer edge, so the field's edge stays under the 2 px border
    alignIndicator();
}

void RetroFuturaGUI::ColorPicker::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);

    if(!_colorPickerBackground)
        return;

    _border.SetPosition(_position + Vector3(0.0f, 0.0f, 0.01f));
    _colorPickerBackground->SetPosition(_position);
    alignIndicator();
}

const RetroFuturaGUI::Vector3 RetroFuturaGUI::ColorPicker::GetColorRGBF() const
{
    return _rgbaf.GetXYZ();
}

const RetroFuturaGUI::Vector4 RetroFuturaGUI::ColorPicker::GetColorRGBAF() const
{
    return _rgbaf;
}

u32 RetroFuturaGUI::ColorPicker::GetColorRGB() const
{
    return _rgba >> 8;
}

u32 RetroFuturaGUI::ColorPicker::GetColorRGBA() const
{
    return _rgba;
}

void RetroFuturaGUI::ColorPicker::SetBrightness(const f32 brightness, const bool emitSignal)
{
    _brightness = std::clamp(brightness, 0.0f, 1.0f);
    updateColor(emitSignal);
}

f32 RetroFuturaGUI::ColorPicker::GetBrightness() const
{
    return _brightness;
}

void RetroFuturaGUI::ColorPicker::SetAlpha(const f32 alpha, const bool emitSignal)
{
    _alpha = std::clamp(alpha, 0.0f, 1.0f);
    updateColor(emitSignal);
}

f32 RetroFuturaGUI::ColorPicker::GetAlpha() const
{
    return _alpha;
}

void RetroFuturaGUI::ColorPicker::EnableAlpha(const bool enable, const bool emitSignal)
{
    _useAlpha = enable;
    updateColor(emitSignal);
}

bool RetroFuturaGUI::ColorPicker::IsAlphaEnabled() const
{
    return _useAlpha;
}

void RetroFuturaGUI::ColorPicker::SetColor(const Vector4& color, const bool emitSignal)
{
    /*learn more: 
        https://en.wikipedia.org/wiki/HSL_and_HSV
        https://www.alvyray.com/Papers/CG/color78.pdf
    */
    const Vector4 clamped { Vector4::Clamp(color, Vector4(0.0f), Vector4(1.0f)) };
    const f32 
        maxChannel { std::max(clamped._R, std::max(clamped._G, clamped._B)) },
        minChannel { std::min(clamped._R, std::min(clamped._G, clamped._B)) },
        chroma { maxChannel - minChannel }; //grayscale

    _brightness = maxChannel;
    _alpha = clamped._A;

    //black has no saturation and gray has no hue: keep the old ones, so brightening again restores the color
    if(0.0f < maxChannel)
        _saturation = chroma / maxChannel;

    if(0.0f < chroma)
    {
        f32 sector {}; //position on the hue circle in sixths, 0..6

        if(maxChannel == clamped._R)
        {
            sector = (clamped._G - clamped._B) / chroma;

            if(0.0f > sector)
                sector += 6.0f; //the magentas, just below a full turn.
        }
        else if(maxChannel == clamped._G)
            sector = (clamped._B - clamped._R) / chroma + 2.0f;
        else
            sector = (clamped._R - clamped._G) / chroma + 4.0f;

        _hue = sector / 6.0f;
    }

    updateColor(emitSignal);
}

void RetroFuturaGUI::ColorPicker::SetColor(const Vector3& color, const bool emitSignal)
{
    SetColor(Vector4(color, _alpha), emitSignal); //keeps the current alpha
}

void RetroFuturaGUI::ColorPicker::Connect_OnColorChanged(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onColorChangedAsync.Connect(slot);
    else
        _onColorChanged.Connect(slot);
}

void RetroFuturaGUI::ColorPicker::Disconnect_OnColorChanged(const typename Signal<>::Slot& slot)
{
    _onColorChanged.Disconnect(slot);
    _onColorChangedAsync.Disconnect(slot);
}

RetroFuturaGUI::Border& RetroFuturaGUI::ColorPicker::GetBorder()
{
    return _border;
}

const RetroFuturaGUI::Border& RetroFuturaGUI::ColorPicker::GetBorder() const
{
    return _border;
}

RetroFuturaGUI::ColorPickerIndicator& RetroFuturaGUI::ColorPicker::GetIndicator()
{
    return _indicator;
}

const RetroFuturaGUI::ColorPickerIndicator& RetroFuturaGUI::ColorPicker::GetIndicator() const
{
    return _indicator;
}

void RetroFuturaGUI::ColorPicker::interact()
{
    if(!_colorPickerBackground)
        return;

    const PointerState pointer { readPointer() };
    const bool isPressStart { pointer._LeftButtonPressed && !_wasClicked };
    _wasClicked = pointer._LeftButtonPressed;

    if(!pointer._LeftButtonPressed || pointer._IsCaptured || !_isEnabledFlag) //releasing, a ScrollView taking the pointer or disabling ends the drag
        _isIndicatorDragging = false;

    if(!_isEnabledFlag)
    {
        _isIndicatorHeld = false;
        setBorderStates(ColorState::Disabled, ColorState::Disabled);
        return;
    }

    if(interactWithSelection())
        return;

    if(pointer._IsCaptured || !pointer._HasPosition) //ScrollView above has taken the pointer, or it is outside the window
    {
        setBorderStates(ColorState::Enabled, ColorState::Enabled);
        return;
    }

    const Vector2
        fieldSize { _colorPickerBackground->GetSize() },
        fieldPoint { toFieldSpace(pointer._Position) };
    const bool isPointerOnField { isOnField(fieldPoint, fieldSize) };

    if(isPressStart && isPointerOnField) //a press anywhere on the field moves the indicator there and starts dragging it
        _isIndicatorDragging = true;

    if(_isIndicatorDragging)
    {
        pickColorAt(fieldPoint, fieldSize); //keeps following past the field's edge, held on the edge
        setBorderStates(ColorState::Clicked, ColorState::Clicked);
        return;
    }

    const bool isPointerOnIndicator { isPointInsideRect(pointer._Position, Vector3(_indicator.GetSize(), 0.0f), _indicator.GetPosition(), Vector3(0.0f)) };
    setBorderStates(isPointerOnField ? ColorState::Hover : ColorState::Enabled, isPointerOnIndicator ? ColorState::Hover : ColorState::Enabled);
}

bool RetroFuturaGUI::ColorPicker::takeSelectionDirection([[maybe_unused]] const SelectionDirection direction)
{
    return _isIndicatorHeld;
}

bool RetroFuturaGUI::ColorPicker::takeSelectionBack()
{
    const bool wasHeld { _isIndicatorHeld };
    _isIndicatorHeld = false;
    return wasHeld;
}

bool RetroFuturaGUI::ColorPicker::interactWithSelection()
{
    if(!isSelected()) //the mouse took over or another window came to the front
    {
        _isIndicatorHeld = false;
        return false;
    }

    if(readSelectionPress()._IsStart)
    {
        _isIndicatorHeld = !_isIndicatorHeld;
        _lastMotionTime = std::chrono::steady_clock::now();
    }

    if(!_isIndicatorHeld)
    {
        setBorderStates(ColorState::Hover, ColorState::Enabled);
        return true;
    }

    moveHeldIndicator();
    setBorderStates(ColorState::Clicked, ColorState::Clicked);
    return true;
}

void RetroFuturaGUI::ColorPicker::moveHeldIndicator()
{
    if(!_colorPickerBackground)
        return;

    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };
    const f32 seconds { std::min(std::chrono::duration<f32>(now - _lastMotionTime).count(), _longestMotionTime) };
    _lastMotionTime = now;
    const Vector2 motion { readSelectionMotion() };

    if(0.0f == motion.GetLength())
        return;

    //Pushed past the edge it slides along it
    const Vector2 fieldSize { _colorPickerBackground->GetSize() };
    pickColorAt(_indicatorPosition.GetXY() + motion * fieldSize * _heldIndicatorSpeed * seconds, fieldSize);
}

void RetroFuturaGUI::ColorPicker::setBorderStates(const ColorState fieldState, const ColorState indicatorState)
{
    _border.SetColorState(fieldState);
    _indicator.SetColorState(indicatorState);
}

void RetroFuturaGUI::ColorPicker::alignIndicator()
{
    if(!_colorPickerBackground)
        return;

    const Vector2 fieldSize { _colorPickerBackground->GetSize() };
    Vector2 fieldPoint {};

    if(_colorPickerType == ColorPickerType::Square)
    {
        fieldPoint = (Vector2(_hue, _saturation) - 0.5f) * fieldSize;
    }
    else
    {
        const f32 hueAngle { _hue * static_cast<f32>(Math::Tau) };
        fieldPoint = _saturation * 0.5f * std::min(fieldSize._X, fieldSize._Y) * Vector2(std::cos(hueAngle), std::sin(hueAngle));
    }

    // In front of the field (0.0) and its border (0.01), laid out untilted: the frame turns it with the widget.
    _indicatorPosition = Vector3(fieldPoint, 0.02f);
    _indicator.SetPosition(_position + _indicatorPosition);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::ColorPicker::toFieldSpace(const Vector2& point) const
{
    return point - _position.GetXY(); //the point is already in the untilted layout (readPointer).
}

bool RetroFuturaGUI::ColorPicker::isOnField(const Vector2& fieldPoint, const Vector2& fieldSize) const
{
    if(_colorPickerType == ColorPickerType::Square)
        return std::abs(fieldPoint._X) <= fieldSize._X * 0.5f && std::abs(fieldPoint._Y) <= fieldSize._Y * 0.5f;

    return fieldPoint.GetLength() <= 0.5f * std::min(fieldSize._X, fieldSize._Y);
}

void RetroFuturaGUI::ColorPicker::pickColorAt(const Vector2& fieldPoint, const Vector2& fieldSize)
{
    if(0.0f >= fieldSize._X || 0.0f >= fieldSize._Y) //nothing to pick from before the first SetSize
        return;

    f32
        hue { _hue },
        saturation { 0.0f };

    if(_colorPickerType == ColorPickerType::Square)
    {
        // Same layout as ColorSquare.fs: hue left to right, saturation bottom to top
        hue = std::clamp(fieldPoint._X / fieldSize._X + 0.5f, 0.0f, 1.0f);
        saturation = std::clamp(fieldPoint._Y / fieldSize._Y + 0.5f, 0.0f, 1.0f);
    }
    else
    {
        // Same layout as ColorCircle.fs: hue counter-clockwise from red at the right, saturation from the center out
        const f32 distance { fieldPoint.GetLength() };

        if(0.0f < distance) //the center has no hue, keep the old one
            hue = static_cast<f32>(Math::FractionalPart(std::atan2(fieldPoint._Y, fieldPoint._X) / static_cast<f32>(Math::Tau)));

        saturation = std::min(distance / (0.5f * std::min(fieldSize._X, fieldSize._Y)), 1.0f);
    }

    if(hue == _hue && saturation == _saturation) //the pointer hasn't moved, so no signal
        return;

    _hue = hue;
    _saturation = saturation;
    updateColor(true);
}

void RetroFuturaGUI::ColorPicker::updateColor(const bool emitSignal)
{
    _rgbaf = Vector4(_brightness * Vector3::Interpolate(Vector3(1.0f), ColorField::GetHueColor(_hue), _saturation), _useAlpha ? _alpha : 1.0f);

    const Vector4 channels { (_rgbaf * 255.0f).GetRounded() };
    const auto toByte = [](const f32 channel) { return static_cast<u32>(channel); };
    _rgba = toByte(channels._R) << 24 | toByte(channels._G) << 16 | toByte(channels._B) << 8 | toByte(channels._A); //alpha in the low byte, like the 0x000000FF default

    _indicator.SetColor(_rgbaf);
    alignIndicator();

    if(!emitSignal)
        return;

    _onColorChanged.Emit();
    _onColorChangedAsync.EmitAsync();
}

