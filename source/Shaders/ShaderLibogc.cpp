#include "Shader.hpp"
#include "GxDraw.hpp"
#include <span>

//GX has no clip planes. Only one upright rectangle on the screen. A tilted ClipScope cuts at the box around it, so what it holds
//can reach past its slanted edges. Text cuts its glyphs at its own box (TextLibogc.cpp)
void RetroFuturaGUI::Shader::enableClipPlanes(const u32 count, const u32)
{
    GxDraw::SetClip(std::span<const Vector4>(_clipPlanes).first(count), _clipBoxView);
}

void RetroFuturaGUI::Shader::clearDepthBuffer()
{
    GxDraw::ClearDepth();
}

bool RetroFuturaGUI::Shader::enableDepthTest(const bool enable)
{
    return GxDraw::EnableDepthTest(enable);
}