#include "ShadowRectangle.hpp"

RetroFuturaGUI::ShadowRectangle::ShadowRectangle(Projection* projection, DropShadow* shadow)
    : IRectangle(projection), _shadow(shadow)
{
}

void RetroFuturaGUI::ShadowRectangle::SetCaster(const ShadowCaster& caster)
{
    if(!_shadow)
        return;

    //Scaled around the caster's center, then moved. The quad grows by the blur. Half of which fades outside the shape
    const f32 scale { _shadow->getShownScale() };
    _blur = _shadow->getShownBlur();
    _shapeSize = caster._Size * scale;
    _ringWidth = caster._RingWidth * scale;
    SetSize(_shapeSize + Vector2(_blur + 2.0f));
    SetPosition(caster._Position + Vector3(_shadow->getShownOffset(), -_depthOffset));
    SetCornerRadii(caster._CornerRadii * scale);
    SetCutCorners(caster._CutCorners);
    SetSkew(caster._Skew);
}