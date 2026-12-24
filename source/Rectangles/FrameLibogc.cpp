#include "Frame.hpp"

//Its shape and fill so far. Gaps, glass, rasters and images are yet to come
void RetroFuturaGUI::Frame::Draw()
{
    if(_colors.empty())
        return;

    if(0.0f >= _borderWidth)
        return;

    drawShape(_borderWidth);
}