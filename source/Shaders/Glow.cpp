#include "Glow.hpp"
#include <algorithm>

RetroFuturaGUI::Glow::Glow()
    : StateFillStyle(Vector4(1.0f, 1.0f, 1.0f, 0.75f))
{
    _width.Jump(8.0f);
}

void RetroFuturaGUI::Glow::SetWidth(const f32 width)
{
    _widthLayer.Set(std::max(width, 0.0f));
    resolveNumbers();
}

f32 RetroFuturaGUI::Glow::GetWidth() const
{
    return _width.GetTarget();
}

RetroFuturaGUI::Flash& RetroFuturaGUI::Glow::GetFlash()
{
    return _flash;
}

const RetroFuturaGUI::Flash& RetroFuturaGUI::Glow::GetFlash() const
{
    return _flash;
}

f32 RetroFuturaGUI::Glow::getShownWidth() const
{
    return _width.Get();
}

void RetroFuturaGUI::Glow::SetLevel(std::span<const f32> level, const f32 widthAtFull)
{
    _level = level;
    _levelWidth = widthAtFull;
}

f32 RetroFuturaGUI::Glow::getDrawnWidth() const
{
    f32 level { 0.0f };

    for(const f32 value : _level)
        level += value / static_cast<f32>(_level.size());

    return std::max(_width.Get() + _flash.getWidth() + level * _levelWidth, 0.0f);
}

bool RetroFuturaGUI::Glow::isDrawn() const
{
    return IsShown() || _flash.isRunning();
}

bool RetroFuturaGUI::Glow::mayBeDrawn() const
{
    return IsShown() || _flash.hasSteps();
}

void RetroFuturaGUI::Glow::colorStateChanged(const ColorState state)
{
    _flash.followState(state);
}

std::span<const RetroFuturaGUI::Vector4> RetroFuturaGUI::Glow::getDrawnColors()
{
    return _flash.applyTo(FillStyle::getShownColors(), IsShown());
}

f32 RetroFuturaGUI::Glow::getGlyphProgress() const
{
    return _width.GetProgress();
}

const RetroFuturaGUI::FlavorEffect& RetroFuturaGUI::Glow::pickFlavor(const FlavorPart& part) const
{
    return part.GetGlow();
}

void RetroFuturaGUI::Glow::resolveNumbers()
{
    resolveNumber(_widthLayer, _width, 8.0f, &FlavorEffect::GetWidth, true);

    //The first flavor with a flash lends it its settings, unless the glow sets its own
    const FlavorEffect* styled { findFlavorEffect([](const FlavorEffect& effect) { return effect.GetFlash().hasSteps(); }) };
    _flash.followStyle(styled ? &styled->GetFlash() : nullptr);
}

bool RetroFuturaGUI::Glow::resetNumber(const EffectSetting setting)
{
    switch(setting)
    {
        case EffectSetting::Width:
            _widthLayer.Reset();
            return true;
        default:
            return false;
    }
}