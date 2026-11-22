#include "ColorSetupCode.hpp"
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <format>

void RetroFuturaGUI::Prefabs::ColorSetupCode::Initialize()
{
    if(!_widgets._Mode)
        return;

    if(!_widgets._Preview)
        return;

    if(!_widgets._AlphaFlag)
        return;

    if(!_widgets._Picker)
        return;

    for(const std::string_view mode : { "RGB", "HSV", "RGBF" })
        _widgets._Mode->AddItem(mode);

    _widgets._Mode->SetIndex(static_cast<uSize>(_mode), false);
    _widgets._Preview->EnableDualPreview(true);
    _isAlphaEnabled = _widgets._AlphaFlag->GetValue();
    applyAlpha();
    applyMode();
    takeColor(_widgets._Picker->GetColorRGBAF(), ColorSource::Picker);
    showColor(ColorSource::Text); //the sliders too, which start from their markup values.
}

void RetroFuturaGUI::Prefabs::ColorSetupCode::FromPicker()
{
    if(!_widgets._Picker)
        return;

    takeColor(_widgets._Picker->GetColorRGBAF(), ColorSource::Picker);
}

void RetroFuturaGUI::Prefabs::ColorSetupCode::FromSliders()
{
    if(!_widgets._HueSlider)
        return;

    if(!_widgets._SaturationSlider)
        return;

    if(!_widgets._ValueSlider)
        return;

    if(!_widgets._AlphaSlider)
        return;

    //The sliders hold the hue and saturation even where the color can't tell them, so they're taken as they are.
    _hsv = glm::vec3(_widgets._HueSlider->GetValue<f32>(), _widgets._SaturationSlider->GetValue<f32>(), _widgets._ValueSlider->GetValue<f32>());

    if(_isAlphaEnabled)
        _alpha = _widgets._AlphaSlider->GetValue<f32>();

    _color = glm::vec4(toRgb(_hsv), _isAlphaEnabled ? _alpha : 1.0f);
    showColor(ColorSource::Sliders);
}

void RetroFuturaGUI::Prefabs::ColorSetupCode::FromHex()
{
    if(!_widgets._HexBox)
        return;

    const std::optional<glm::vec4> color { fromHex(_widgets._HexBox->GetText().GetString()) };
    _widgets._HexBox->SetInvalid(!color.has_value());

    if(!color)
        return;

    takeColor(*color, ColorSource::Text);
}

void RetroFuturaGUI::Prefabs::ColorSetupCode::FromComponents()
{
    const std::optional<glm::vec4> color { readComponents() };

    if(!color)
        return;

    takeColor(*color, ColorSource::Text);
}

void RetroFuturaGUI::Prefabs::ColorSetupCode::AlphaChanged()
{
    if(!_widgets._AlphaFlag)
        return;

    _isAlphaEnabled = _widgets._AlphaFlag->GetValue();
    _color.a = _isAlphaEnabled ? _alpha : 1.0f;
    applyAlpha();
    showColor(ColorSource::Text);
}

void RetroFuturaGUI::Prefabs::ColorSetupCode::ModeChanged()
{
    if(!_widgets._Mode)
        return;

    _mode = static_cast<Mode>(std::min<uSize>(_widgets._Mode->GetSelectedIndex(), static_cast<uSize>(Mode::RGBF)));
    applyMode();
    showText();
}

void RetroFuturaGUI::Prefabs::ColorSetupCode::takeColor(const glm::vec4& color, const ColorSource source)
{
    _hsv = toHsv(glm::vec3(color), _hsv);

    if(_isAlphaEnabled)
        _alpha = color.a;

    _color = glm::vec4(glm::vec3(color), _isAlphaEnabled ? _alpha : 1.0f);
    showColor(source);
}

void RetroFuturaGUI::Prefabs::ColorSetupCode::showColor(const ColorSource source)
{
    if(!_widgets._Picker)
        return;

    if(!_widgets._Preview)
        return;

    if(!_widgets._HueSlider)
        return;

    if(!_widgets._SaturationSlider)
        return;

    if(!_widgets._ValueSlider)
        return;

    if(!_widgets._AlphaSlider)
        return;

    if(ColorSource::Picker != source)
        _widgets._Picker->SetColor(_color, false);

    _widgets._Preview->SetPreviewColor(_color);

    if(ColorSource::Sliders != source)
    {
        _widgets._HueSlider->SetValue<f32>(_hsv.x, false);
        _widgets._SaturationSlider->SetValue<f32>(_hsv.y, false);
        _widgets._ValueSlider->SetValue<f32>(_hsv.z, false);
        _widgets._AlphaSlider->SetValue<f32>(_alpha, false);
    }

    showText();
}

void RetroFuturaGUI::Prefabs::ColorSetupCode::showText()
{
    if(!_widgets._HexBox)
        return;

    if(!_widgets._FirstBox)
        return;

    if(!_widgets._SecondBox)
        return;

    if(!_widgets._ThirdBox)
        return;

    if(!_widgets._FourthBox)
        return;

    _widgets._HexBox->SetInvalid(false);
    _widgets._HexBox->GetText().SetString(toHex(_color, _isAlphaEnabled), false);

    const std::array boxes { _widgets._FirstBox.Get(), _widgets._SecondBox.Get(), _widgets._ThirdBox.Get(), _widgets._FourthBox.Get() };

    switch(_mode)
    {
        case Mode::HSV:
        {
            const std::array values { static_cast<i32>(std::lround(_hsv.x)), toWhole(_hsv.y, 100.0f), toWhole(_hsv.z, 100.0f), toWhole(_color.a, 100.0f) };

            for(uSize index = 0; boxes.size() > index; ++index)
                boxes[index]->SetValue<i32>(values[index], false);
        } break;
        case Mode::RGBF:
        {
            for(uSize index = 0; boxes.size() > index; ++index)
                boxes[index]->SetValue<f32>(_color[static_cast<glm::length_t>(index)], false);
        } break;
        default: //RGB
        {
            for(uSize index = 0; boxes.size() > index; ++index)
                boxes[index]->SetValue<i32>(toWhole(_color[static_cast<glm::length_t>(index)], 255.0f), false);
        } break;
    }
}

void RetroFuturaGUI::Prefabs::ColorSetupCode::applyMode()
{
    if(!_widgets._FirstLabel)
        return;

    if(!_widgets._SecondLabel)
        return;

    if(!_widgets._ThirdLabel)
        return;

    if(!_widgets._FirstBox)
        return;

    if(!_widgets._SecondBox)
        return;

    if(!_widgets._ThirdBox)
        return;

    if(!_widgets._FourthBox)
        return;

    const bool isHsv { Mode::HSV == _mode };
    _widgets._FirstLabel->GetText().SetString(isHsv ? "H" : "R", false);
    _widgets._SecondLabel->GetText().SetString(isHsv ? "S" : "G", false);
    _widgets._ThirdLabel->GetText().SetString(isHsv ? "V" : "B", false);

    const std::array boxes { _widgets._FirstBox.Get(), _widgets._SecondBox.Get(), _widgets._ThirdBox.Get(), _widgets._FourthBox.Get() };

    for(uSize index = 0; boxes.size() > index; ++index)
    {
        switch(_mode)
        {
            case Mode::HSV:
            {
                boxes[index]->SetMinValue<i32>(0, false);
                boxes[index]->SetMaxValue<i32>(0 == index ? 360 : 100, false); //the hue in degrees, the rest in percent.
            } break;
            case Mode::RGBF:
            {
                boxes[index]->SetMinValue<f32>(0.0f, false);
                boxes[index]->SetMaxValue<f32>(1.0f, false);
                boxes[index]->SetDecimalPrecision(3, false);
            } break;
            default: //RGB
            {
                boxes[index]->SetMinValue<i32>(0, false);
                boxes[index]->SetMaxValue<i32>(255, false);
            } break;
        }
    }
}

void RetroFuturaGUI::Prefabs::ColorSetupCode::applyAlpha()
{
    if(!_widgets._Picker)
        return;

    if(!_widgets._Sliders)
        return;

    if(!_widgets._Components)
        return;

    _widgets._Picker->EnableAlpha(_isAlphaEnabled, false);

    for(const std::string_view name : { "AlphaLabel", "AlphaSlider" })
        _widgets._Sliders->ShowWidget(name, _isAlphaEnabled);

    for(const std::string_view name : { "FourthLabel", "FourthBox" })
        _widgets._Components->ShowWidget(name, _isAlphaEnabled);
}

std::optional<glm::vec4> RetroFuturaGUI::Prefabs::ColorSetupCode::readComponents() const
{
    if(!_widgets._FirstBox)
        return std::nullopt;

    if(!_widgets._SecondBox)
        return std::nullopt;

    if(!_widgets._ThirdBox)
        return std::nullopt;

    if(!_widgets._FourthBox)
        return std::nullopt;

    const std::array boxes { _widgets._FirstBox.Get(), _widgets._SecondBox.Get(), _widgets._ThirdBox.Get(), _widgets._FourthBox.Get() };
    const uSize count { _isAlphaEnabled ? boxes.size() : boxes.size() - 1 };
    glm::vec4 values { 0.0f, 0.0f, 0.0f, 1.0f };

    for(uSize index = 0; count > index; ++index)
    {
        if(!boxes[index]->FitsExpectedType())
            return std::nullopt;

        values[static_cast<glm::length_t>(index)] = boxes[index]->GetValue<f32>();
    }

    switch(_mode)
    {
        case Mode::HSV:
            return glm::vec4(toRgb(glm::vec3(values.x, values.y / 100.0f, values.z / 100.0f)), _isAlphaEnabled ? values.w / 100.0f : 1.0f);
        case Mode::RGBF:
            return glm::clamp(values, glm::vec4(0.0f), glm::vec4(1.0f));
        default: //RGB
            return glm::vec4(glm::vec3(values) / 255.0f, _isAlphaEnabled ? values.w / 255.0f : 1.0f);
    }
}

glm::vec3 RetroFuturaGUI::Prefabs::ColorSetupCode::toHsv(const glm::vec3& rgb, const glm::vec3& fallback)
{
    const f32
        highest { std::max({ rgb.r, rgb.g, rgb.b }) },
        lowest { std::min({ rgb.r, rgb.g, rgb.b }) },
        delta { highest - lowest };

    //Black has no saturation of its own and a grey no hue, so those stay as they were.
    if(0.0f >= highest)
        return glm::vec3(fallback.x, fallback.y, 0.0f);

    const f32 saturation { delta / highest };

    if(0.0f >= delta)
        return glm::vec3(fallback.x, saturation, highest);

    f32 hue { 0.0f };

    if(highest == rgb.r)
        hue = 60.0f * std::fmod((rgb.g - rgb.b) / delta, 6.0f);
    else if(highest == rgb.g)
        hue = 60.0f * ((rgb.b - rgb.r) / delta + 2.0f);
    else
        hue = 60.0f * ((rgb.r - rgb.g) / delta + 4.0f);

    return glm::vec3(0.0f > hue ? hue + 360.0f : hue, saturation, highest);
}

glm::vec3 RetroFuturaGUI::Prefabs::ColorSetupCode::toRgb(const glm::vec3& hsv)
{
    const f32
        hue { std::fmod(std::max(hsv.x, 0.0f), 360.0f) / 60.0f },
        chroma { hsv.z * hsv.y },
        second { chroma * (1.0f - std::abs(std::fmod(hue, 2.0f) - 1.0f)) },
        lowest { hsv.z - chroma };

    glm::vec3 rgb { 0.0f };

    switch(static_cast<i32>(hue))
    {
        case 0: rgb = glm::vec3(chroma, second, 0.0f); break;
        case 1: rgb = glm::vec3(second, chroma, 0.0f); break;
        case 2: rgb = glm::vec3(0.0f, chroma, second); break;
        case 3: rgb = glm::vec3(0.0f, second, chroma); break;
        case 4: rgb = glm::vec3(second, 0.0f, chroma); break;
        default: rgb = glm::vec3(chroma, 0.0f, second); break;
    }

    return rgb + glm::vec3(lowest);
}

std::string RetroFuturaGUI::Prefabs::ColorSetupCode::toHex(const glm::vec4& color, const bool withAlpha)
{
    const std::string rgb { std::format("#{:02X}{:02X}{:02X}", toWhole(color.r, 255.0f), toWhole(color.g, 255.0f), toWhole(color.b, 255.0f)) };
    return withAlpha ? rgb + std::format("{:02X}", toWhole(color.a, 255.0f)) : rgb;
}

std::optional<glm::vec4> RetroFuturaGUI::Prefabs::ColorSetupCode::fromHex(std::string_view text)
{
    while(!text.empty() && ' ' == text.front())
        text.remove_prefix(1);

    while(!text.empty() && ' ' == text.back())
        text.remove_suffix(1);

    if(!text.empty() && '#' == text.front())
        text.remove_prefix(1);

    if(6 != text.size() && 8 != text.size())
        return std::nullopt;

    glm::vec4 color { 1.0f };

    for(uSize channel = 0; text.size() / 2 > channel; ++channel)
    {
        u32 byte { 0 };
        const char* first { text.data() + channel * 2 };
        const std::from_chars_result read { std::from_chars(first, first + 2, byte, 16) };

        if(std::errc {} != read.ec || first + 2 != read.ptr)
            return std::nullopt;

        color[static_cast<glm::length_t>(channel)] = static_cast<f32>(byte) / 255.0f;
    }

    return color;
}

i32 RetroFuturaGUI::Prefabs::ColorSetupCode::toWhole(const f32 channel, const f32 scale)
{
    return static_cast<i32>(std::lround(std::clamp(channel, 0.0f, 1.0f) * scale));
}
