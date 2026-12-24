#include "Shader.hpp"
#include "GxDraw.hpp"

//GX has no clip planes, so a ClipScope cuts nothing yet. Text cuts its glyphs at its own box (TextLibogc.cpp)
void RetroFuturaGUI::Shader::enableClipPlanes(const u32, const u32)
{
}

void RetroFuturaGUI::Shader::clearDepthBuffer()
{
    GxDraw::ClearDepth();
}
