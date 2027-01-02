#include "GlyphPulse.hpp"
#include <algorithm>
#include <cmath>

void RetroFuturaGUI::GlyphPulse::Show(const bool show)
{
    _isShown = show;
}

bool RetroFuturaGUI::GlyphPulse::IsShown() const
{
    return _isShown;
}

void RetroFuturaGUI::GlyphPulse::SetData(std::span<const f32> values)
{
    _values = values;
}

void RetroFuturaGUI::GlyphPulse::SetScaleAmount(const f32 amount)
{
    _scaleAmount = amount;
}

f32 RetroFuturaGUI::GlyphPulse::GetScaleAmount() const
{
    return _scaleAmount;
}

void RetroFuturaGUI::GlyphPulse::SetRotateAmount(const f32 degrees)
{
    _rotateAmount = degrees;
}

f32 RetroFuturaGUI::GlyphPulse::GetRotateAmount() const
{
    return _rotateAmount;
}

void RetroFuturaGUI::GlyphPulse::SetPeakColor(const Vector4& color)
{
    _peakColor = color;
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::GlyphPulse::GetPeakColor() const
{
    return _peakColor;
}

void RetroFuturaGUI::GlyphPulse::SetGlowAmount(const f32 amount)
{
    _glowAmount = std::clamp(amount, 0.0f, 1.0f);
}

f32 RetroFuturaGUI::GlyphPulse::GetGlowAmount() const
{
    return _glowAmount;
}

uSize RetroFuturaGUI::GlyphPulse::readValues(std::array<f32, _MaxValueCount>* values) const
{
    if(!values)
        return 0;

    if(!_isShown)
        return 0;

    const uSize count { std::min(_values.size(), _MaxValueCount) };

    for(uSize index { 0 }; index < count; ++index)
    {
        const uSize
            first { index * _values.size() / count },
            end { (index + 1) * _values.size() / count };
        f32 sum { 0.0f };

        for(uSize value { first }; value < end; ++value)
            sum += std::isfinite(_values[value]) ? _values[value] : 0.0f; //a formula may hand out infinity

        (*values)[index] = sum / static_cast<f32>(end - first);
    }

    return count;
}