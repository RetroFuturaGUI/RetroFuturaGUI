#include "Window.hpp"
#include "Surface.hpp"
#include "GlApi.hpp"
#include <array>

void RetroFuturaGUI::Window::beginFrame()
{
    if(!_window)
        return;

    //A popup over the one screen (Android) draws over the window under it, so it keeps its colors and starts with a fresh depth only
    glClear(_window->IsOverlay() ? GL_DEPTH_BUFFER_BIT : GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    //Color blends as usual. Alpha only ever adds up, so a semi-transparent widget on the opaque background leaves the window
    //opaque there, instead of lowering its alpha and letting the desktop show through. The result is premultiplied by alpha,
    //which is what the compositor expects of a transparent framebuffer.
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
}

void RetroFuturaGUI::Window::setUpContext()
{
    if(!_window)
        return;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f); //what is left where nothing draws, the corners outside the background: invisible
    applyViewport();
}

void RetroFuturaGUI::Window::applyViewport()
{
    if(!_window)
        return;

    //The layout is in its own pixels, GL draws into the framebuffer's, more of them on a dense screen (Surface::GetContentScale)
    i32
        framebufferWidth { _width },
        framebufferHeight { _height };
    _window->GetFramebufferSize(framebufferWidth, framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
}

void RetroFuturaGUI::Window::drawGapGlow()
{
    if(!_border)
        return;

    if(!_background)
        return;

    if(!_background->_backgroundPlane)
        return;

    if(!_border->_borderFrame)
        return;

    if(!_border->_hasBackgroundGap || !_border->GetGlow().IsShown())
        return;

    //The cut took the frame's inward glow out of the gap along with what the scenes drew there. Drawn again where the
    //fill left no mark in the stencil, it shows in the gap only, as the background left it. At the frame's own depth, so
    //under the window's perspective its edge lands on the frame's. One drawn deeper would come out smaller
    Plane& fill { *_background->_backgroundPlane };
    std::array<GLboolean, 4> colorMask { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };
    glGetBooleanv(GL_COLOR_WRITEMASK, colorMask.data());

    glEnable(GL_STENCIL_TEST);
    glStencilMask(0xFF);
    glClear(GL_STENCIL_BUFFER_BIT);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    Shader::ClearDepth();
    fill.Draw(); //marks the fill alone
    glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);

    glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    Shader::ClearDepth(); //the fill's depth would hide the glow, which lies in front of it now
    _border->drawInwardGlow(_border->_borderFrame->GetPosition()._Z - Border::_glowDepthOffset); //where the frame draws its outward one
    glDisable(GL_STENCIL_TEST);
}
