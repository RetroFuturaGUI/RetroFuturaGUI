#include "GlowRectangle.hpp"
#include "GxFade.hpp"
#include "GxFill.hpp"
#include "GxGaps.hpp"

void RetroFuturaGUI::GlowRectangle::Draw()
{
    if(!_glow)
        return;

    if(!_glow->isDrawn())
        return;

    if(0.0f >= _width)
        return;

    const GxFade fade
    {
        ._Kind = GlowEdge::Inner == _edge ? GxFade::Kind::InwardGlow : GxFade::Kind::Glow,
        ._Width = _width,
        ._RingWidth = _ringWidth,
        ._CasterOpacity = _casterOpacity * Shader::GetDrawOpacity()
    };
    drawShape(_shapeSize, 0.0f, fade, _glow->makeFill(_shapeSize), GxGaps {});
}