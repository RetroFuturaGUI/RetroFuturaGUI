#include "Window.hpp"
#include "Surface.hpp"
#include "WindowTab.hpp"
#include "Scene.hpp"
#include "PlatformBridge.hpp"
#include "EnvironmentView.hpp"
#include <algorithm>
#include <utility>


void RetroFuturaGUI::Window::RequestCursorIcon(Surface* surface, const PlatformBridge::CursorIcon icon)
{
    //The window keys arrive at is the one on screen: the host's while this one sits in a WindowTab, the view's for a world seen through it
    Window* window { FromSurface(KeyboardWindowOf(EnvironmentView::redirectWindow(surface))) };

    if(!window)
        return;

    window->_requestedCursorIcon = icon;
}

void RetroFuturaGUI::Window::ReadWheel(Surface* surface, PointerState& pointer)
{
    pointer._Wheel = Vector2(0.0f);
    pointer._Drag = Vector2(0.0f);
    pointer._PinchScale = 1.0f;

    //The window on screen, which is the host's while this one sits in a tab. It reads the mouse each frame, so it keeps what was taken
    const Window* window { FromSurface(KeyboardWindowOf(EnvironmentView::redirectWindow(surface))) };

    if(!window)
        return;

    if(!window->_hasPointer)
        return;

    if(!window->_window)
        return;

    const PlatformBridge::WheelDelta wheel { PlatformBridge::Input::GetWheelDelta() };

    //A finger's drag comes in the screen's pixels, y down, The layout's are fewer on a dense screen, and run up
    const f32 contentScale { window->_window->GetContentScale() };
    const Vector2 drag { wheel._DragX / contentScale, -wheel._DragY / contentScale };

    if(!HasWheelPart(window->_takenWheelParts, WheelParts::Horizontal))
    {
        pointer._Wheel._X = wheel._X;
        pointer._Drag._X = drag._X;
    }

    if(!HasWheelPart(window->_takenWheelParts, WheelParts::Vertical))
    {
        pointer._Wheel._Y = wheel._Y;
        pointer._Drag._Y = drag._Y;
    }

    if(!HasWheelPart(window->_takenWheelParts, WheelParts::Pinch))
        pointer._PinchScale = PlatformBridge::Input::GetPinchScale();
}

void RetroFuturaGUI::Window::TakeWheel(Surface* surface, const WheelParts parts)
{
    Window* window { FromSurface(KeyboardWindowOf(EnvironmentView::redirectWindow(surface))) };

    if(!window)
        return;

    window->_takenWheelParts = window->_takenWheelParts | parts;
}

RetroFuturaGUI::Surface* RetroFuturaGUI::Window::GetKeyboardWindow() const
{
    const Window* host { getTabHostWindow() };

    if(!host)
        return _window;

    return host->GetKeyboardWindow();
}

void RetroFuturaGUI::Window::TakeKeyboardInput() const
{
    Surface* keyboardWindow { GetKeyboardWindow() };

    if(!keyboardWindow)
        return;

    keyboardWindow->TakeKeyboardInput();
}

RetroFuturaGUI::Surface* RetroFuturaGUI::Window::KeyboardWindowOf(Surface* surface)
{
    const Window* window { FromSurface(surface) };

    if(!window)
        return surface;

    return window->GetKeyboardWindow();
}

void RetroFuturaGUI::Window::FilterPointer(PointerState& pointer, [[maybe_unused]] const IHierarchyNode* reader) const
{
    //The mouse is on another window lying over this one, or holds a press that began on another window: to this window's
    //widgets it is outside, so they let go of their hover. The press stays visible, so a text box still ends its editing.
    if(!_hasPointer)
        pointer._HasPosition = false;

    if(_ignoreHeldPress)
        pointer._LeftButtonPressed = false;

    //A popup lies over everything below it, so to their widgets the mouse is elsewhere and they let go of their hover. Not a
    //capture, which would freeze them as they were. The press stays visible, so a text box below still ends its editing
    if(IsBlockedByPopup())
        pointer._HasPosition = false;

    if(!_tabHost)
        return;

    if(!_tabHost->IsEnabled())
        pointer._IsCaptured = true;
}

void RetroFuturaGUI::Window::Connect_OnFilesDropped(const typename Signal<std::vector<std::string>, Vector2>::Slot& slot, const bool async)
{
    if(async)
        _onFilesDroppedAsync.Connect(slot);
    else
        _onFilesDropped.Connect(slot);
}

void RetroFuturaGUI::Window::Disconnect_OnFilesDropped(const typename Signal<std::vector<std::string>, Vector2>::Slot& slot)
{
    _onFilesDropped.Disconnect(slot);
    _onFilesDroppedAsync.Disconnect(slot);
}

void RetroFuturaGUI::Window::pollInput()
{
    const bool isMouseButtonDown { PlatformBridge::Input::IsMouseButtonDown(PlatformBridge::MouseButton::Left) };
    _takenWheelParts = WheelParts::None; //a new frame's wheel

    //The mouse is read for the whole screen, so only the topmost window under the cursor takes it, and a press stays with the
    //window it landed on until it is let go: a click never reaches a window lying underneath, and a drag carries on over others
    if(!isMouseButtonDown || !_wasMouseButtonDown)
        _hasPointer = isUnderMouse();

    setCursorPosition();

    //Once the button is up, a press held from before this window took the mouse is over
    if(!isMouseButtonDown)
        _ignoreHeldPress = false;

    if (isMouseButtonDown && !_wasMouseButtonDown && !_ignoreHeldPress && _hasPointer) //press
        setResizeState(true);
    else if (!isMouseButtonDown && _wasMouseButtonDown) //release
        setResizeState(false);

    _wasMouseButtonDown = isMouseButtonDown;

    resize();
}

bool RetroFuturaGUI::Window::isUnderMouse() const
{
    if(!_window)
        return false;

    return _window->IsUnderMouse();
}

bool RetroFuturaGUI::Window::getCursorPosition(i32& x, i32& y) const
{
    if(!_window)
        return false;

    return _window->GetMousePosition(x, y);
}

void RetroFuturaGUI::Window::setCursorPosition()
{
    i32 x { 0 }, y { 0 };
    getCursorPosition(x, y);
    _cursorPosX = x;
    _cursorPosY = y;
}

void RetroFuturaGUI::Window::setCursorIcon()
{
    if(!_window)
        return;

    ResizeEdge edge { resizeEdgeAt(_cursorPosX, _cursorPosY) };

    if(!canResize(edge))
        edge = ResizeEdge::None;

    PlatformBridge::CursorIcon icon { _requestedCursorIcon }; //the widgets' icon, unless the mouse is at an edge the window resizes from
    _requestedCursorIcon = PlatformBridge::CursorIcon::Arrow; //each frame's widgets ask anew

    switch(edge)
    {
        case ResizeEdge::TopLeft:
        case ResizeEdge::BottomRight:
            icon = PlatformBridge::CursorIcon::ResizeTopLeftBottomRight;
        break;
        case ResizeEdge::TopRight:
        case ResizeEdge::BottomLeft:
            icon = PlatformBridge::CursorIcon::ResizeTopRightBottomLeft;
        break;
        case ResizeEdge::Left:
        case ResizeEdge::Right:
            icon = PlatformBridge::CursorIcon::ResizeHorizontal;
        break;
        case ResizeEdge::Top:
        case ResizeEdge::Bottom:
            icon = PlatformBridge::CursorIcon::ResizeVertical;
        break;
        default:
        break;
    }

    if(icon == _cursorIcon)
        return;

    _cursorIcon = icon;

    _window->SetCursorIcon(icon);
}

void RetroFuturaGUI::Window::setResizeState(const bool isPressed)
{
    if(!_window)
        return;

    if(isPressed)
    {
        i32 x { 0 }, y { 0 };
        getCursorPosition(x, y);
        _window->GetPosition(_windowPosX, _windowPosY);
        _absoluteCursorPosX = x + _windowPosX;
        _absoluteCursorPosY = y + _windowPosY;
        _cursorPosX = x;
        _cursorPosY = y;
        _prevResizeX = _absoluteCursorPosX;
        _prevResizeY = _absoluteCursorPosY;

        //The button is read for the whole screen, so a press in another window arrives here too. Outside this window every
        //position would count as near an edge, so only a press inside it may start a resize.
        if(0.0 > _cursorPosX || 0.0 > _cursorPosY || static_cast<f64>(_width) <= _cursorPosX || static_cast<f64>(_height) <= _cursorPosY)
            return;

        _resizeEdge = resizeEdgeAt(_cursorPosX, _cursorPosY);

        if(!canResize(_resizeEdge))
            _resizeEdge = ResizeEdge::None;

        if (_resizeEdge != ResizeEdge::None)
            _isResizing = true;
    } 
    else
    {
        _isResizing = false;
        _resizeEdge = ResizeEdge::None;
    }
}

void RetroFuturaGUI::Window::resize()
{
    if(!_window)
        return;

    if (!_isResizing) 
        return;

    i32 rx { 0 }, ry { 0 };
    getCursorPosition(rx, ry);
    _window->GetPosition(_windowPosX, _windowPosY);
    _absoluteCursorPosX = rx + _windowPosX;
    _absoluteCursorPosY = ry + _windowPosY;

    f64
        deltaX { _absoluteCursorPosX - _prevResizeX },
        deltaY { _absoluteCursorPosY - _prevResizeY };
    i32
        newWidth { _width },
        newHeight { _height },
        newPosX { _windowPosX },
        newPosY { _windowPosY };

    switch(_resizeEdge)
    {
        case ResizeEdge::TopLeft:
            newWidth = _width - (i32)deltaX;
            newHeight = _height - (i32)deltaY;
            newPosX = _windowPosX + (i32)deltaX;
            newPosY = _windowPosY + (i32)deltaY;
        break;
        case ResizeEdge::TopRight:
            newWidth = _width + (i32)deltaX;
            newHeight = _height - (i32)deltaY;
            newPosY = _windowPosY + (i32)deltaY;
        break;
        case ResizeEdge::BottomLeft:
            newWidth = _width - (i32)deltaX;
            newHeight = _height + (i32)deltaY;
            newPosX = _windowPosX + (i32)deltaX;
        break;
        case ResizeEdge::BottomRight:
            newWidth = _width + (i32)deltaX;
            newHeight = _height + (i32)deltaY;
        break;
        case ResizeEdge::Left:
            newWidth = _width - (i32)deltaX;
            newPosX = _windowPosX + (i32)deltaX;
        break;
        case ResizeEdge::Right:
            newWidth = _width + (i32)deltaX;
        break;
        case ResizeEdge::Top:
            newHeight = _height - (i32)deltaY;
            newPosY = _windowPosY + (i32)deltaY;
        break;
        case ResizeEdge::Bottom:
            newHeight = _height + (i32)deltaY;
        break;
        default:
        break;
    }

    _prevResizeX = _absoluteCursorPosX;
    _prevResizeY = _absoluteCursorPosY;
    _width = std::max<i32>(newWidth, _minWindowSpan);
    _height = std::max<i32>(newHeight, _minWindowSpan);
    _windowPosX = newPosX;
    _windowPosY = newPosY;
    _window->SetPosition(_windowPosX, _windowPosY);
    _window->SetSize(_width, _height);
    _windowSizeChanged = true;
}

RetroFuturaGUI::Window::ResizeEdge RetroFuturaGUI::Window::resizeEdgeAt(const f64 x, const f64 y) const
{
    const bool
        nearLeft { x < _boundaryThreshold },
        nearRight { x > _width - _boundaryThreshold },
        nearTop { y < _boundaryThreshold },
        nearBottom { y > _height - _boundaryThreshold };

    //Corners first, so the cursor near one resizes both of its edges
    if(nearTop && nearLeft)
        return ResizeEdge::TopLeft;

    if(nearTop && nearRight)
        return ResizeEdge::TopRight;

    if(nearBottom && nearLeft)
        return ResizeEdge::BottomLeft;

    if(nearBottom && nearRight)
        return ResizeEdge::BottomRight;

    if(nearLeft)
        return ResizeEdge::Left;

    if(nearRight)
        return ResizeEdge::Right;

    if(nearTop)
        return ResizeEdge::Top;

    if(nearBottom)
        return ResizeEdge::Bottom;

    return ResizeEdge::None;
}

bool RetroFuturaGUI::Window::canResize(const ResizeEdge edge) const
{
    if(IsInTab())
        return false;

    if(IsBlockedByPopup())
        return false;

    if(!_dockHost)
        return true;

    switch(_dockHostEdge)
    {
        case DockEdge::Top:
            return ResizeEdge::Top == edge;
        case DockEdge::Right:
            return ResizeEdge::Right == edge;
        case DockEdge::Bottom:
            return ResizeEdge::Bottom == edge;
        case DockEdge::Left:
            return ResizeEdge::Left == edge;
        default:
            return false;
    }
}

void RetroFuturaGUI::Window::dropCallback(Surface* surface, const int32_t pathCount, const char* paths[])
{
    Window* window { FromSurface(surface) };

    if(!window)
        return;

    DroppedFiles dropped {};

    for(uSize index { 0 }; index < static_cast<uSize>(pathCount); ++index)
    {
        if(!paths[index])
            continue;

        dropped._Paths.emplace_back(paths[index]);
    }

    // pointer where the files were released
    i32
        x { 0 },
        y { 0 };

    if(window->getCursorPosition(x, y) && window->_projection)
        dropped._Position = Vector2(static_cast<f32>(x), window->_projection->GetResolution()._Y - static_cast<f32>(y));

    window->_droppedFiles.push_back(std::move(dropped));
}

void RetroFuturaGUI::Window::emitDroppedFiles()
{
    if(_droppedFiles.empty())
        return;

    //Taken off first, since a slot may open a popup or drop again
    std::vector<DroppedFiles> dropped { std::move(_droppedFiles) };
    _droppedFiles.clear();

    if(IsBlockedByPopup())
        return;

    for(const DroppedFiles& files : dropped)
    {
        _onFilesDroppedAsync.EmitAsync(files._Paths, files._Position);
        _onFilesDropped.Emit(files._Paths, files._Position);
    }
}

void RetroFuturaGUI::Window::interactContent()
{
    interactLasagna();

    for(Scene* scene : _scenes)
    {
        if(!isSceneShown(scene))
            continue;

        scene->Interact();
    }
}

void RetroFuturaGUI::Window::interactLasagna()
{
    if(!_lasagna)
        return;

    _lasagna->Interact();
}