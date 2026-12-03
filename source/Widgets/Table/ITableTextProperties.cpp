#include "ITableTextProperties.hpp"

 const std::string& RetroFuturaGUI::ITableTextProperties::GetText() const
{
    if(!_text)
        return _content;

    return _text->GetTextUTF8();
}

void RetroFuturaGUI::ITableTextProperties::SetFontFamily(std::string_view fontFamily, const f32 fontSize, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight fontWeight)
{
    _fontFamily = fontFamily;
    _fontSize = FontManager::ToPixels(fontSize, sizeUnit);
    _slant = slant;
    _fontWeight = fontWeight;

    if(!_text)
        return;

    _text->SetFontFamily(fontFamily, fontSize, sizeUnit, slant, fontWeight);
}

const std::string& RetroFuturaGUI::ITableTextProperties::GetFontFamily() const
{
    return _fontFamily;
}

PlatformBridge::Fonts::Slant RetroFuturaGUI::ITableTextProperties::GetFontSlant() const
{
    return _slant;
}

PlatformBridge::Fonts::Weight RetroFuturaGUI::ITableTextProperties::GetFontWeight() const
{
    return _fontWeight;
}

f32 RetroFuturaGUI::ITableTextProperties::GetFontSize(const FontSizeUnit sizeUnit) const
{
    return FontManager::FromPixels(_fontSize, sizeUnit);
}

void RetroFuturaGUI::ITableTextProperties::SetTextAlignment(const TextAlignment alignment)
{
    _textAlignment = alignment;

    if(!_text)
        return;

    _text->SetTextAlignment(alignment);
}

RetroFuturaGUI::TextAlignment RetroFuturaGUI::ITableTextProperties::GetTextAlignment() const
{
    return _textAlignment;
}

void RetroFuturaGUI::ITableTextProperties::SetTextPadding(const f32 padding)
{
    _textPadding = padding;

    if(!_text)
        return;

    _text->SetTextPadding(padding);
}

f32 RetroFuturaGUI::ITableTextProperties::GetTextPadding() const
{
    return _textPadding;
}

f32 RetroFuturaGUI::ITableTextProperties::GetTextWidth() const
{
    return _text ? _text->GetWidth() : 0.0f;
}

void RetroFuturaGUI::ITableTextProperties::SetTextColorState(const ColorState state)
{
    _textColorState = state;
    setTextColors();
}

void RetroFuturaGUI::ITableTextProperties::applyTextSettings()
{
    if(!_text)
        return;

    if(!_fontFamily.empty())
        _text->SetFontFamily(_fontFamily, _fontSize, FontSizeUnit::Pixels, _slant, _fontWeight);

    _text->SetTextAlignment(_textAlignment);
    _text->SetTextPadding(_textPadding);
    setTextColors();
}

void RetroFuturaGUI::ITableTextProperties::setTextColors()
{
    if(!_text)
        return;

    switch(_textColorState)
    {
        case ColorState::Enabled:
            if(!_textColorEnabled.empty())
                _text->SetColors(_textColorEnabled);
            break;
        case ColorState::Clicked:
            if(!_textColorClicked.empty())
                _text->SetColors(_textColorClicked);
            break;
        case ColorState::Hover:
            if(!_textColorHover.empty())
                _text->SetColors(_textColorHover);
            break;
        case ColorState::Selected:
            if(!_textColorSelected.empty())
                _text->SetColors(_textColorSelected);
            else if(!_textColorEnabled.empty())
                _text->SetColors(_textColorEnabled);
            break;
        default: //Disabled
            if(!_textColorDisabled.empty())
                _text->SetColors(_textColorDisabled);
    }
}