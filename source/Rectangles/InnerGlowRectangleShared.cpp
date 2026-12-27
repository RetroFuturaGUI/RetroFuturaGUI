#include "InnerGlowRectangle.hpp"

RetroFuturaGUI::InnerGlowRectangle::InnerGlowRectangle(Projection* projection, InnerGlow* innerGlow)
    : IRectangle(projection), _innerGlow(innerGlow)
{
}

void RetroFuturaGUI::InnerGlowRectangle::SetCaster(const ShadowCaster& caster)
{
    if(!_innerGlow)
        return;

    //As big as the caster! The glow never leaves its shape
    _width = _innerGlow->getDrawnWidth();
    _offset = _innerGlow->getShownOffset();
    _shapeSize = caster._Size;
    _ringWidth = caster._RingWidth;
    SetSize(_shapeSize);
    SetPosition(caster._Position);
    SetCornerRadii(caster._CornerRadii);
    SetCutCorners(caster._CutCorners);
    SetSkew(caster._Skew);
}