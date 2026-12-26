#include "Window.hpp"
#include "Surface.hpp"
#include "GxDraw.hpp"

void RetroFuturaGUI::Window::beginFrame()
{
    if(!_window)
        return;

    //The screen was cleared as the last frame was copied out. A popup draws over it and starts with a fresh depth only
    if(_window->IsOverlay())
        GxDraw::ClearDepth();

    applyViewport();
}

void RetroFuturaGUI::Window::setUpContext()
{
    applyViewport();
}

void RetroFuturaGUI::Window::applyViewport()
{
    if(!_window)
        return;

    i32
        framebufferWidth { _width },
        framebufferHeight { _height },
        layoutWidth { _width },
        layoutHeight { _height };
    _window->GetFramebufferSize(framebufferWidth, framebufferHeight);
    _window->GetSize(layoutWidth, layoutHeight);
    GxDraw::SetViewport(static_cast<u32>(framebufferWidth), static_cast<u32>(framebufferHeight), static_cast<u32>(layoutWidth));
}

void RetroFuturaGUI::Window::drawGapGlow()
{
    //No frame glows on GX yet
}