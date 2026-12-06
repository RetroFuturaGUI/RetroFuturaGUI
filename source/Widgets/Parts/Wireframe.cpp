#include "Wireframe.hpp"
#include <algorithm>

RetroFuturaGUI::Wireframe::Wireframe()
    : StateFillStyle(glm::vec4(1.0f))
{
    _width.Jump(2.0f);
}

void RetroFuturaGUI::Wireframe::SetWidth(const f32 width)
{
    _widthLayer.Set(std::max(width, 0.0f));
    resolveNumbers();
}

f32 RetroFuturaGUI::Wireframe::GetWidth() const
{
    return _width.GetTarget();
}

RetroFuturaGUI::Glow& RetroFuturaGUI::Wireframe::GetGlow()
{
    return _glow;
}

const RetroFuturaGUI::Glow& RetroFuturaGUI::Wireframe::GetGlow() const
{
    return _glow;
}

void RetroFuturaGUI::Wireframe::SetEdges(const WireframeEdges edges)
{
    _edges = edges;
}

RetroFuturaGUI::WireframeEdges RetroFuturaGUI::Wireframe::GetEdges() const
{
    return _edges;
}

f32 RetroFuturaGUI::Wireframe::getShownWidth() const
{
    return _width.Get();
}

const RetroFuturaGUI::FlavorEffect& RetroFuturaGUI::Wireframe::pickFlavor(const FlavorPart& part) const
{
    return part.GetOutline(); //no flavor styles a wireframe yet, so nothing is read from it
}

void RetroFuturaGUI::Wireframe::resolveNumbers()
{
    resolveNumber(_widthLayer, _width, 2.0f, &FlavorEffect::GetWidth, true);
}

bool RetroFuturaGUI::Wireframe::resetNumber(const EffectSetting setting)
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

void RetroFuturaGUI::Wireframe::colorStateChanged(const ColorState state)
{
    _glow.SetColorState(state);
}