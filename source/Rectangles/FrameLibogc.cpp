#include "Frame.hpp"
#include "GxFade.hpp"
#include "GxFill.hpp"
#include "GxGaps.hpp"

//Its shape, its fill, its image, its raster and its gaps. Glass is yet to come
void RetroFuturaGUI::Frame::Draw()
{
    if(_colors.empty())
        return;

    if(0.0f >= _borderWidth)
        return;

    drawShape(_scale, _borderWidth, GxFade {}, makeFill(_scale), GxGaps { ._Edges = GetPackedBorderGaps(), ._Depth = _borderWidth });
}