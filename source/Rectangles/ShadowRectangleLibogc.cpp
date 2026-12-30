#include "ShadowRectangle.hpp"
#include "GxFade.hpp"
#include "GxFill.hpp"
#include "GxGaps.hpp"

void RetroFuturaGUI::ShadowRectangle::Draw()
{
    if(!_shadow)
        return;

    if(!_shadow->IsShown())
        return;

    //The shadow's fill, which this rectangle draws in place of its own
    drawShape(_shapeSize, 0.0f, GxFade { ._Kind = GxFade::Kind::Shadow, ._Width = _blur, ._RingWidth = _ringWidth }, _shadow->makeFill(_shapeSize), GxGaps {});
}