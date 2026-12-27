#include "Frame.hpp"
#include "GxFade.hpp"
#include "GxFill.hpp"

//Its shape, its fill, its image and its raster. Gaps and glass are yet to come
void RetroFuturaGUI::Frame::Draw()
{
    if(_colors.empty())
        return;

    if(0.0f >= _borderWidth)
        return;

    drawShape(_scale, _borderWidth, GxFade {}, makeFill(_scale));
}