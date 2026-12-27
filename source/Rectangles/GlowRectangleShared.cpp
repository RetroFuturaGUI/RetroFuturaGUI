#include "GlowRectangle.hpp"

RetroFuturaGUI::GlowRectangle::GlowRectangle(Projection* projection, Glow* glow)
    : IRectangle(projection), _glow(glow)
{
}

void RetroFuturaGUI::GlowRectangle::SetCaster(const ShadowCaster& caster, const GlowEdge edge)
{
    if(!_glow)
        return;

    //Outward the quad grows by the width on every side. Inward the glow stays within the ring, as big as the caster
    _edge = edge;
    _width = _glow->getDrawnWidth();
    _shapeSize = caster._Size;
    _ringWidth = caster._RingWidth;
    _casterOpacity = caster._Opacity;
    SetSize(GlowEdge::Outer == edge ? _shapeSize + Vector2(_width * 2.0f + 2.0f) : _shapeSize);
    SetPosition(caster._Position);
    SetCornerRadii(caster._CornerRadii);
    SetCutCorners(caster._CutCorners);
    SetSkew(caster._Skew);
}