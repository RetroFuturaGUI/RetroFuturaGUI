#include "InnerGlowRectangle.hpp"
#include "GxFade.hpp"
#include "GxFill.hpp"

//Gaps in the border over it are yet to come, since the border itself has none yet
void RetroFuturaGUI::InnerGlowRectangle::Draw()
{
    if(!_innerGlow)
        return;

    if(!_innerGlow->isDrawn())
        return;

    if(0.0f >= _width)
        return;

    drawShape(_shapeSize, 0.0f, GxFade { ._Kind = GxFade::Kind::InnerGlow, ._Width = _width, ._RingWidth = _ringWidth, ._Offset = _offset }, _innerGlow->makeFill(_shapeSize));
}