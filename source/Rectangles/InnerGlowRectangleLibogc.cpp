#include "InnerGlowRectangle.hpp"
#include "GxFade.hpp"
#include "GxFill.hpp"
#include "GxGaps.hpp"

void RetroFuturaGUI::InnerGlowRectangle::Draw()
{
    if(!_innerGlow)
        return;

    if(!_innerGlow->isDrawn())
        return;

    if(0.0f >= _width)
        return;

    drawShape(_shapeSize, 0.0f, GxFade { ._Kind = GxFade::Kind::InnerGlow, ._Width = _width, ._RingWidth = _ringWidth, ._Offset = _offset }, _innerGlow->makeFill(_shapeSize), GxGaps { ._Edges = _edgeCutouts, ._Depth = _edgeCutoutDepth });
}