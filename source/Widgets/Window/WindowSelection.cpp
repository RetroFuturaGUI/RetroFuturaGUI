#include "Window.hpp"
#include "Surface.hpp"
#include "EnvironmentView.hpp"
#include "TextEditor.hpp"
#include "Scene.hpp"
#include "PlatformBridge.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <limits>
#include <ranges>
#include <utility>

RetroFuturaGUI::IWidget* RetroFuturaGUI::Window::GetSelectedWidget() const
{
    const Window* root { this };

    while(root->_dockHost)
        root = root->_dockHost;

    return root->_selectedWidget.Get();
}

RetroFuturaGUI::InputDevice RetroFuturaGUI::Window::GetForegroundInputDevice()
{
    return _foregroundInputDevice;
}

u32 RetroFuturaGUI::Window::GetForegroundControllerId()
{
    return _foregroundControllerId;
}

void RetroFuturaGUI::Window::Connect_OnForegroundInputDeviceChanged(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onForegroundInputDeviceChangedAsync.Connect(slot);
    else
        _onForegroundInputDeviceChanged.Connect(slot);
}

void RetroFuturaGUI::Window::Disconnect_OnForegroundInputDeviceChanged(const typename Signal<>::Slot& slot)
{
    _onForegroundInputDeviceChanged.Disconnect(slot);
    _onForegroundInputDeviceChangedAsync.Disconnect(slot);
}

void RetroFuturaGUI::Window::followSelection()
{
    _lastSelectionCandidates.swap(_selectionCandidates);
    _selectionCandidates.clear();
    widenLoneCandidates();

    //Its widget heard of the release last frame
    if(_isConfirmRelease)
        _confirmedWidgets.clear();

    _isConfirmStart = false;
    _isConfirmRelease = false;

    Window* front { findFrontWindow() };
    Window* group { front ? front->getDockRoot() : nullptr };

    //A text that has the keystrokes keeps the arrow keys, Tab, and Enter
    const bool
        isTyping { TextEditor::_keyboardFocus && TextEditor::_keyboardFocus->HasKeyboardFocus() },
        isEditing { isTyping && TextEditor::_keyboardFocus->IsEditing() };

    if(front && !isTyping)
        front->TakeKeyboardInput();

    const InputDevice previousDevice { _foregroundInputDevice };
    const u32 previousControllerId { _foregroundControllerId };
    const bool isMouseInUse { isMouseUsed() };
    const bool isPopupInFront { front && WindowRole::Popup == front->_role };
    const SelectionInput input { readSelectionInput(nullptr != front && !isTyping, nullptr != front, !isPopupInFront) };

    if(isMouseInUse)
        _foregroundInputDevice = InputDevice::Mouse;
    else if(input._IsUsed)
    {
        _foregroundInputDevice = input._Device;
        _foregroundControllerId = input._ControllerId;
    }

    if(previousDevice != _foregroundInputDevice || (InputDevice::Controller == _foregroundInputDevice && previousControllerId != _foregroundControllerId))
    {
        _onForegroundInputDeviceChangedAsync.EmitAsync();
        _onForegroundInputDeviceChanged.Emit();
    }

    const SelectionCandidate* selected { group ? group->findSelectedCandidate() : nullptr };

    if(selected) //might have moved or scrolled since the last frame
        group->_selectedCenter = (selected->_Min + selected->_Max) * 0.5f;

    //The press goes to the widget it started on, wherever the selection went meanwhile
    if(_isConfirmHeld && !input._IsConfirmDown)
    {
        _isConfirmHeld = false;
        _isConfirmRelease = true;
    }

    if(group && !isMouseInUse && input._IsUsed)
    {
        //A direction, Tab or, confirm while the selection was hidden only shows it again where it was
        const bool
            wasShown { InputDevice::Mouse != previousDevice },
            moves { wasShown || !group->_selectedWidget };

        if(0 != input._WindowStep)
        {
            if(!isEditing) //else Y and X make a space and delete (see ControllerTyping)
                stepToWindow(front, input._WindowStep);
        }
        else if(input._IsBackPressed && wasShown)
            group->followBack(front);
        else if(input._IsNextWidget && moves)
            group->selectNextWidget();
        else if(SelectionDirection::None != input._Direction && moves)
            group->followDirection(input._Direction, input._IsFromWiiRemote);
        else if(input._IsConfirmStart && !group->_selectedWidget)
            group->moveSelection(SelectionDirection::None);
        else if(input._IsConfirmStart && wasShown && !_isConfirmHeld)
        {
            _isConfirmStart = true;
            _isConfirmHeld = true;
        }
    }

    _shownSelection.clear();

    if(group && InputDevice::Mouse != _foregroundInputDevice)
    {
        const std::vector<IWidget*> chain { findSelectionChain(group->_selectedWidget.Get()) };
        _shownSelection.assign(chain.begin(), chain.end());
    }

    if(_isConfirmStart)
        _confirmedWidgets = _shownSelection;
}

RetroFuturaGUI::Window* RetroFuturaGUI::Window::findFrontWindow()
{
    for(Window* window : getAllWindows())
    {
        if(!window)
            continue;

        Window* top { window->getTopPopupWindow() };
        const bool
            isWindowInFront { window->_window && window->_window->IsFocused() },
            isPopupInFront { top->_window && top->_window->IsFocused() };

        if(isWindowInFront || isPopupInFront)
            return top;
    }

    return nullptr;
}

bool RetroFuturaGUI::Window::isMouseUsed()
{
    const PlatformBridge::WheelDelta wheel { PlatformBridge::Input::GetWheelDelta() };
    const bool
        isMoved { isCursorMoved() },
        isPressed { PlatformBridge::Input::IsMouseButtonDown(PlatformBridge::MouseButton::Left)
            || PlatformBridge::Input::IsMouseButtonDown(PlatformBridge::MouseButton::Right)
            || PlatformBridge::Input::IsMouseButtonDown(PlatformBridge::MouseButton::Middle) },
        isWheelTurned { 0.0f != wheel._X || 0.0f != wheel._Y || 0.0f != wheel._DragX || 0.0f != wheel._DragY || 1.0f != PlatformBridge::Input::GetPinchScale() };

    return isMoved || isPressed || isWheelTurned;
}

bool RetroFuturaGUI::Window::isCursorMoved()
{
    const std::vector<Window*>& windows { getAllWindows() };

    if(windows.empty())
        return false;

    const Window* first { windows.front() };

    if(!first)
        return false;

    const Surface* surface { first->_window };

    if(!surface)
        return false;

    //Read through the first window wherever the cursor is. Its place there plus the window's own is its place on the screen
    IntVector2
        cursor { 0 },
        windowPosition { 0 };

    if(!surface->GetMousePosition(cursor._X, cursor._Y))
        return false;

    surface->GetPosition(windowPosition._X, windowPosition._Y);
    cursor += windowPosition;

    const bool isMoved { cursor != _lastCursorPosition };
    _lastCursorPosition = cursor;
    return isMoved;
}

RetroFuturaGUI::Window::SelectionInput RetroFuturaGUI::Window::readSelectionInput(const bool keysAllowed, const bool controllersAllowed, const bool backKeyAllowed)
{
    const bool isConfirmKeyDown { PlatformBridge::Input::IsKeyDown(PB_KEY_RETURN) || PlatformBridge::Input::IsKeyDown(PB_KEY_KP_ENTER) || PlatformBridge::Input::IsKeyDown(PB_KEY_SPACE) };
    const bool isConfirmKeyStart { keysAllowed && isConfirmKeyDown && !_wasConfirmKeyDown };
    _wasConfirmKeyDown = isConfirmKeyDown;

    const u32 escapePressCount { PlatformBridge::Input::GetKeyPressCount(PB_KEY_ESCAPE) };
    const bool isBackKeyPressed { keysAllowed && backKeyAllowed && escapePressCount != _escapePressCountSeen };
    _escapePressCountSeen = escapePressCount;

    //Tab steps to the next widget. Shift+Tab to the next window
    const SelectionDirection keyDirection { keysAllowed ? readKeyDirection() : SelectionDirection::None };
    const bool
        isShiftDown { PlatformBridge::Input::IsKeyDown(PB_KEY_SHIFT_L) || PlatformBridge::Input::IsKeyDown(PB_KEY_SHIFT_R) },
        isTabPressed { keysAllowed && 0 < PlatformBridge::Input::GetKeyStrokeCount(PB_KEY_TAB) };

    //The first controller holding a direction or pressing a button gives it
    SelectionDirection heldDirection { SelectionDirection::None };
    u32
        directionControllerId { 0 },
        buttonControllerId { 0 };
    i32 controllerWindowStep { 0 };
    bool
        isConfirmButtonDown { false },
        isBackButtonPressed { false },
        isHeldByWiiRemote { false };

    for(const PlatformBridge::Controller& controller : PlatformBridge::Controllers::GetControllers())
    {
        const ControllerReading reading { readController(controller) };

        if(SelectionDirection::None == heldDirection && SelectionDirection::None != reading._Direction)
        {
            heldDirection = reading._Direction;
            directionControllerId = controller._Id;
            isHeldByWiiRemote = PlatformBridge::ControllerKind::WiiRemote == controller._Kind;
        }

        if(!isConfirmButtonDown && reading._IsConfirmDown)
        {
            isConfirmButtonDown = true;
            buttonControllerId = controller._Id;
        }

        if(0 == controllerWindowStep && (reading._IsNextWindowPressed || reading._IsPreviousWindowPressed))
        {
            controllerWindowStep = reading._IsNextWindowPressed ? 1 : -1;
            buttonControllerId = controller._Id;
        }

        if(!isBackButtonPressed && reading._IsBackPressed)
        {
            isBackButtonPressed = true;
            buttonControllerId = controller._Id;
        }
    }

    const bool isConfirmButtonStart { controllersAllowed && isConfirmButtonDown && !_wasConfirmButtonDown };
    _wasConfirmButtonDown = isConfirmButtonDown;
    isBackButtonPressed = controllersAllowed && isBackButtonPressed;

    //A held direction steps once. After a delay (_controllerRepeatInterval), a held key repeats
    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };
    SelectionDirection controllerDirection { SelectionDirection::None };

    if(heldDirection != _heldControllerDirection)
    {
        _heldControllerDirection = heldDirection;
        controllerDirection = heldDirection;
        _nextControllerRepeat = now + _controllerRepeatDelay;
    }
    else if(SelectionDirection::None != heldDirection && now >= _nextControllerRepeat)
    {
        controllerDirection = heldDirection;
        _nextControllerRepeat = now + _controllerRepeatInterval;
    }

    if(!controllersAllowed)
    {
        controllerDirection = SelectionDirection::None;
        controllerWindowStep = 0;
    }

    SelectionInput input
    {
        ._Direction = keyDirection,
        ._Device = InputDevice::Keyboard,
        ._ControllerId = 0,
        ._WindowStep = isTabPressed && isShiftDown ? 1 : 0,
        ._IsUsed = SelectionDirection::None != keyDirection || isTabPressed || isConfirmKeyStart || isBackKeyPressed,
        ._IsNextWidget = isTabPressed && !isShiftDown,
        ._IsFromWiiRemote = false,
        ._IsConfirmStart = isConfirmKeyStart || isConfirmButtonStart,
        ._IsConfirmDown = isConfirmKeyDown || isConfirmButtonDown,
        ._IsBackPressed = isBackKeyPressed || isBackButtonPressed
    };

    if(SelectionDirection::None == controllerDirection && !isConfirmButtonStart && !isBackButtonPressed && 0 == controllerWindowStep)
        return input;

    input._IsUsed = true;
    input._Device = InputDevice::Controller;
    input._ControllerId = SelectionDirection::None != controllerDirection ? directionControllerId : buttonControllerId;

    if(SelectionDirection::None == input._Direction)
    {
        input._Direction = controllerDirection;
        input._IsFromWiiRemote = SelectionDirection::None != controllerDirection && isHeldByWiiRemote;
    }

    if(0 == input._WindowStep)
        input._WindowStep = controllerWindowStep;

    return input;
}

RetroFuturaGUI::SelectionDirection RetroFuturaGUI::Window::readKeyDirection()
{
    constexpr std::array<std::pair<u32, SelectionDirection>, 4> keys
    {{
        { static_cast<u32>(PB_KEY_UP), SelectionDirection::Up },
        { static_cast<u32>(PB_KEY_DOWN), SelectionDirection::Down },
        { static_cast<u32>(PB_KEY_LEFT), SelectionDirection::Left },
        { static_cast<u32>(PB_KEY_RIGHT), SelectionDirection::Right }
    }};

    for(const auto& [key, direction] : keys)
    {
        if(0 < PlatformBridge::Input::GetKeyStrokeCount(key))
            return direction;
    }

    return SelectionDirection::None;
}

RetroFuturaGUI::Window::ControllerReading RetroFuturaGUI::Window::readController(const PlatformBridge::Controller& controller)
{
    const u32 id { controller._Id };

    //Held upright, its pad's arrows point where they are printed. It has no X and Y - its directions move on into other windows
    if(PlatformBridge::ControllerKind::WiiRemote == controller._Kind)
    {
        return ControllerReading
        {
            ._Direction = toDirection(PlatformBridge::Controllers::IsWiiRemoteButtonDown(id, PlatformBridge::WiiRemoteButton::DirectionalPadUp),
                PlatformBridge::Controllers::IsWiiRemoteButtonDown(id, PlatformBridge::WiiRemoteButton::DirectionalPadDown),
                PlatformBridge::Controllers::IsWiiRemoteButtonDown(id, PlatformBridge::WiiRemoteButton::DirectionalPadLeft),
                PlatformBridge::Controllers::IsWiiRemoteButtonDown(id, PlatformBridge::WiiRemoteButton::DirectionalPadRight)),
            ._IsConfirmDown = PlatformBridge::Controllers::IsWiiRemoteButtonDown(id, PlatformBridge::WiiRemoteButton::A),
            ._IsBackPressed = PlatformBridge::ControllerButtonState::Pressed == PlatformBridge::Controllers::GetWiiRemoteButtonState(id, PlatformBridge::WiiRemoteButton::B),
            ._IsNextWindowPressed = false,
            ._IsPreviousWindowPressed = false
        };
    }

    if(PlatformBridge::ControllerKind::GameCube == controller._Kind)
    {
        const SelectionDirection pad { toDirection(PlatformBridge::Controllers::IsGameCubeButtonDown(id, PlatformBridge::GameCubeButton::DirectionalPadUp),
            PlatformBridge::Controllers::IsGameCubeButtonDown(id, PlatformBridge::GameCubeButton::DirectionalPadDown),
            PlatformBridge::Controllers::IsGameCubeButtonDown(id, PlatformBridge::GameCubeButton::DirectionalPadLeft),
            PlatformBridge::Controllers::IsGameCubeButtonDown(id, PlatformBridge::GameCubeButton::DirectionalPadRight)) };
        const Vector2 stick { PlatformBridge::Controllers::GetGameCubeAxis(id, PlatformBridge::GameCubeAxis::StickX), PlatformBridge::Controllers::GetGameCubeAxis(id, PlatformBridge::GameCubeAxis::StickY) };

        return ControllerReading
        {
            ._Direction = SelectionDirection::None != pad ? pad : snapStick(stick),
            ._IsConfirmDown = PlatformBridge::Controllers::IsGameCubeButtonDown(id, PlatformBridge::GameCubeButton::A),
            ._IsBackPressed = PlatformBridge::ControllerButtonState::Pressed == PlatformBridge::Controllers::GetGameCubeButtonState(id, PlatformBridge::GameCubeButton::B),
            ._IsNextWindowPressed = PlatformBridge::ControllerButtonState::Pressed == PlatformBridge::Controllers::GetGameCubeButtonState(id, PlatformBridge::GameCubeButton::Y),
            ._IsPreviousWindowPressed = PlatformBridge::ControllerButtonState::Pressed == PlatformBridge::Controllers::GetGameCubeButtonState(id, PlatformBridge::GameCubeButton::X)
        };
    }

    //A Nintendo pad prints A, B, X and Y where an Xbox pad prints B, A, Y and X
    const bool isNintendo { PlatformBridge::ControllerKind::Nintendo == controller._Kind };
    const PlatformBridge::ControllerButton
        confirmButton { isNintendo ? PlatformBridge::ControllerButton::East : PlatformBridge::ControllerButton::South },
        backButton { isNintendo ? PlatformBridge::ControllerButton::South : PlatformBridge::ControllerButton::East },
        nextWindowButton { isNintendo ? PlatformBridge::ControllerButton::West : PlatformBridge::ControllerButton::North },
        previousWindowButton { isNintendo ? PlatformBridge::ControllerButton::North : PlatformBridge::ControllerButton::West };
    const SelectionDirection pad { toDirection(PlatformBridge::Controllers::IsButtonDown(id, PlatformBridge::ControllerButton::DirectionalPadUp),
        PlatformBridge::Controllers::IsButtonDown(id, PlatformBridge::ControllerButton::DirectionalPadDown),
        PlatformBridge::Controllers::IsButtonDown(id, PlatformBridge::ControllerButton::DirectionalPadLeft),
        PlatformBridge::Controllers::IsButtonDown(id, PlatformBridge::ControllerButton::DirectionalPadRight)) };
    const Vector2 stick
    {
        controller._Axes[static_cast<uSize>(PlatformBridge::ControllerAxis::LeftStickX)],
        controller._Axes[static_cast<uSize>(PlatformBridge::ControllerAxis::LeftStickY)]
    };

    return ControllerReading
    {
        ._Direction = SelectionDirection::None != pad ? pad : snapStick(stick),
        ._IsConfirmDown = PlatformBridge::Controllers::IsButtonDown(id, confirmButton),
        ._IsBackPressed = PlatformBridge::ControllerButtonState::Pressed == PlatformBridge::Controllers::GetButtonState(id, backButton),
        ._IsNextWindowPressed = PlatformBridge::ControllerButtonState::Pressed == PlatformBridge::Controllers::GetButtonState(id, nextWindowButton),
        ._IsPreviousWindowPressed = PlatformBridge::ControllerButtonState::Pressed == PlatformBridge::Controllers::GetButtonState(id, previousWindowButton)
    };
}

RetroFuturaGUI::SelectionDirection RetroFuturaGUI::Window::snapStick(const Vector2& stick)
{
    if(_stickDeadZone > std::max(std::abs(stick._X), std::abs(stick._Y)))
        return SelectionDirection::None;

    if(std::abs(stick._X) > std::abs(stick._Y))
        return 0.0f < stick._X ? SelectionDirection::Right : SelectionDirection::Left;

    return 0.0f < stick._Y ? SelectionDirection::Up : SelectionDirection::Down;
}

RetroFuturaGUI::SelectionDirection RetroFuturaGUI::Window::toDirection(const bool up, const bool down, const bool left, const bool right)
{
    if(up)
        return SelectionDirection::Up;

    if(down)
        return SelectionDirection::Down;

    if(left)
        return SelectionDirection::Left;

    if(right)
        return SelectionDirection::Right;

    return SelectionDirection::None;
}

void RetroFuturaGUI::Window::followDirection(const SelectionDirection direction, const bool isFromWiiRemote)
{
    //The selected widget may use the direction itself (a Slider stepping its value for instance)
    IWidget* offered { findOfferedSelectedWidget() };

    for(IWidget* selected : findSelectionChain(offered) | std::views::reverse)
        if(selected->takeSelectionDirection(direction))
            return;

    if(stepInsideContainers(offered, direction))
        return;

    if(moveSelection(direction))
        return;

    if(!isFromWiiRemote)
        return;

    moveToWindowAhead(direction);
}

void RetroFuturaGUI::Window::followBack(Window* front)
{
    for(IWidget* selected : findSelectionChain(findOfferedSelectedWidget()) | std::views::reverse)
        if(selected->takeSelectionBack()) //selected widget first, then an open list or edit
            return;

    if(!front)
        return;

    IPopup* popup { front->findTopPopupOfWindow() };

    if(!popup)
        return;

    popup->takeBack();
}

RetroFuturaGUI::IPopup* RetroFuturaGUI::Window::findTopPopupOfWindow() const
{
    if(!_popupHost)
        return nullptr;

    if(_popupHost->_popups.empty())
        return nullptr;

    IPopup* top { _popupHost->_popups.back().get() };

    if(!top)
        return nullptr;

    if(this != top->GetWindow())
        return nullptr;

    return top;
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::Window::findOfferedSelectedWidget() const
{
    const SelectionCandidate* selected { findSelectedCandidate() };

    if(!selected)
        return nullptr;

    return selected->_Widget.Get();
}

std::vector<RetroFuturaGUI::IWidget*> RetroFuturaGUI::Window::findSelectionChain(IWidget* selected)
{
    std::vector<IWidget*> chain {};

    for(IWidget* widget { selected }; widget; widget = widget->getInnerSelection())
        chain.push_back(widget);

    return chain;
}

bool RetroFuturaGUI::Window::moveSelection(const SelectionDirection direction)
{
    const SelectionCandidate* candidate { _selectedWidget ? findCandidateAhead(_selectedCenter, direction, nullptr) : findFirstCandidate(nullptr) };

    if(!candidate)
        return false;

    select(*candidate);
    return true;
}

bool RetroFuturaGUI::Window::stepInsideContainers(IWidget* selected, const SelectionDirection direction)
{
    if(!selected)
        return false;

    const SelectionCandidate* ahead { findCandidateAhead(_selectedCenter, direction, nullptr) };
    const IWidget* child { selected };

    for(IWidget* container { dynamic_cast<IWidget*>(selected->_parentWidget) }; container; container = dynamic_cast<IWidget*>(container->_parentWidget))
    {
        //A neighbor in the same child comes first, such as the second button of a card on a ring
        if(ahead && isInside(ahead->_Widget.Get(), child))
            return false;

        IWidget* next { container->stepSelectionInside(*selected, direction) };

        if(!next)
        {
            child = container;
            continue;
        }

        _selectedWidget = WidgetReference<IWidget>(next);
        bringIntoView(next);
        return true;
    }

    return false;
}

void RetroFuturaGUI::Window::selectNextWidget()
{
    std::vector<const SelectionCandidate*> remaining {};

    for(const SelectionCandidate& candidate : _lastSelectionCandidates)
    {
        if(this != candidate._Group || !candidate._Widget)
            continue;

        remaining.push_back(&candidate);
    }

    if(remaining.empty())
        return;

    //Scene by scene according their priority. Then in each scene rows from the top. The topmost widget and those reaching into its height, then from the left
    std::ranges::sort(remaining, [](const SelectionCandidate* first, const SelectionCandidate* second)
    {
        if(first->_Priority != second->_Priority)
            return first->_Priority < second->_Priority;

        return first->_Min._Y < second->_Min._Y;
    });
    std::vector<const SelectionCandidate*> readingOrder {};

    while(!remaining.empty())
    {
        const SelectionCandidate* top { remaining.front() };
        const auto rowEnd { std::stable_partition(remaining.begin(), remaining.end(), [top](const SelectionCandidate* candidate) { return top->_Priority == candidate->_Priority && candidate->_Min._Y < top->_Max._Y; }) };
        std::sort(remaining.begin(), rowEnd, [](const SelectionCandidate* first, const SelectionCandidate* second) { return first->_Min._X < second->_Min._X; });
        readingOrder.insert(readingOrder.end(), remaining.begin(), rowEnd);
        remaining.erase(remaining.begin(), rowEnd);
    }

    //Nothing selected, or the last one (actually the first again)
    const auto current { std::ranges::find_if(readingOrder, [this](const SelectionCandidate* candidate) { return candidate->_Widget.Get() == _selectedWidget.Get(); }) };
    const bool isLast { readingOrder.end() == current || readingOrder.end() == std::next(current) };
    select(isLast ? *readingOrder.front() : **std::next(current));
}

void RetroFuturaGUI::Window::select(const SelectionCandidate& candidate)
{
    _selectedWidget = candidate._Widget;
    _selectedCenter = (candidate._Min + candidate._Max) * 0.5f;
    bringIntoView(_selectedWidget.Get());
}

void RetroFuturaGUI::Window::bringIntoView(IWidget* widget)
{
    //Every container around it. The innermost first. A ScrollView scrolls the cell holding it in and a Carousel turns it to the front
    IWidget* shown { widget };

    for(IWidget* child { widget }; child; )
    {
        IWidget* container { dynamic_cast<IWidget*>(child->_parentWidget) };

        if(!container)
            return;

        container->bringChildIntoView(*child, *shown);
        child = container;

        //These place their widgets in a room of their own, so outside it only their own place counts
        const WidgetTypeID type { container->_widgetTypeID };

        if(WidgetTypeID::Environment == type || WidgetTypeID::Node == type || WidgetTypeID::Carousel == type || WidgetTypeID::GraphHolder == type)
            shown = container;
    }
}

std::vector<RetroFuturaGUI::Window*> RetroFuturaGUI::Window::getSelectionStops()
{
    std::vector<Window*> stops {};

    for(Window* window : getAllWindows())
    {
        if(!window)
            continue;

        if(WindowRole::Normal != window->_role || window->IsInTab() || window->isHiddenOnScreen())
            continue;

        stops.push_back(window);
    }

    return stops;
}

void RetroFuturaGUI::Window::stepToWindow(const Window* front, const i32 step)
{
    if(!front)
        return;

    //A popup keeps the keys and controllers until it closes
    if(WindowRole::Popup == front->_role)
        return;

    const std::vector<Window*> stops { getSelectionStops() };

    if(stops.empty())
        return;

    const i32 count { static_cast<i32>(stops.size()) };
    const auto found { std::ranges::find(stops, front) };
    const i32 index { stops.end() == found ? 0 : static_cast<i32>(std::distance(stops.begin(), found)) };
    Window* target { stops[static_cast<uSize>(((index + step) % count + count) % count)] };

    if(!target)
        return;

    target->enterWindow(Vector2(0.0f), SelectionDirection::None);
}

void RetroFuturaGUI::Window::moveToWindowAhead(const SelectionDirection direction)
{
    const Vector2
        axis { getDirectionAxis(direction) },
        across { -axis._Y, axis._X };
    Window* best { nullptr };
    f32 bestScore { std::numeric_limits<f32>::max() };

    for(Window* window : getSelectionStops())
    {
        if(!window)
            continue;

        if(this == window->getDockRoot())
            continue;

        const DockRect rect { window->getScreenRect() };
        const Vector2
            min { rect._Position },
            max { Vector2(rect._Position) + Vector2(rect._Size) };
        const f32 distanceAhead { ((min + max) * 0.5f - _selectedCenter).DotProduct(axis) };

        if(0.0f >= distanceAhead)
            continue;

        const f32 score { distanceAhead + 2.0f * getDistanceAcross(_selectedCenter, min, max, across) }; //as findCandidateAhead scores widgets

        if(score >= bestScore)
            continue;

        best = window;
        bestScore = score;
    }

    if(!best)
        return;

    best->enterWindow(_selectedCenter, direction);
}

void RetroFuturaGUI::Window::enterWindow(const Vector2& from, const SelectionDirection direction)
{
    if(_window)
        _window->Focus();

    Window* group { getDockRoot() };

    if(!group)
        return;

    //Coming back to a window keeps what was selected in it
    const SelectionCandidate* selected { group->findSelectedCandidate() };

    if(selected && this == selected->_Window)
        return;

    const SelectionCandidate* candidate { group->findCandidateAhead(from, direction, this) };

    if(!candidate)
        candidate = group->findFirstCandidate(this);

    if(!candidate)
        return;

    group->select(*candidate);
}

const RetroFuturaGUI::Window::SelectionCandidate* RetroFuturaGUI::Window::findCandidateAhead(const Vector2& from, const SelectionDirection direction, const Window* inWindow) const
{
    const Vector2
        axis { getDirectionAxis(direction) },
        across { -axis._Y, axis._X };
        
    enum class Rank : u32 //the first ones win
    {
        AheadInView, //straight ahead in the ScrollView the selected widget is in
        InRow, //beside the selected widget on the same line for Left and Right only. Down would skip a column of small check boxes for the next wide slider
        Ahead,
        Beside,
        Covered,
        None
    };

    const bool isSideways { SelectionDirection::Left == direction || SelectionDirection::Right == direction };
    const SelectionCandidate* selected { findSelectedCandidate() };
    const IWidget* selectedView { selected ? selected->_View._Innermost : nullptr };
    const SelectionCandidate* best { nullptr };
    f32 bestScore { std::numeric_limits<f32>::max() };
    Rank bestRank { Rank::None };

    for(const SelectionCandidate& candidate : _lastSelectionCandidates)
    {
        if(this != candidate._Group || !candidate._Widget || candidate._Widget.Get() == _selectedWidget.Get())
            continue;

        if(inWindow && inWindow != candidate._Window)
            continue;

        if(!isWithinReach(candidate))
            continue;

        const f32 distanceAhead { ((candidate._Min + candidate._Max) * 0.5f - from).DotProduct(axis) };

        if(0.0f >= distanceAhead)
            continue;

        //A wide widget above or below reaches past the point both ways with its middle a little to the right. Right goes there only when nothing lies to the right
        const f32 halfLength { std::abs(((candidate._Max - candidate._Min) * 0.5f).DotProduct(axis)) };
        const f32 distanceAcross { getDistanceAcross(from, candidate._Min, candidate._Max, across) };
        Rank rank { Rank::Ahead };

        if(candidate._View._IsCovered)
            rank = Rank::Covered;
        else if(halfLength > distanceAhead)
            rank = Rank::Beside;
        else if(0.0f == distanceAcross && isInside(candidate._Widget.Get(), selectedView))
            rank = Rank::AheadInView;
        else if(isSideways && 0.0f == distanceAcross)
            rank = Rank::InRow;

        if(rank > bestRank)
            continue;

        const f32 score { distanceAhead + 2.0f * distanceAcross };

        if(rank == bestRank && score >= bestScore)
            continue;

        best = &candidate;
        bestScore = score;
        bestRank = rank;
    }

    return best;
}

bool RetroFuturaGUI::Window::isWithinReach(const SelectionCandidate& candidate) const
{
    if(!candidate._View._HiddenBy)
        return true;

    return isInside(_selectedWidget.Get(), candidate._View._HiddenBy);
}

bool RetroFuturaGUI::Window::isInside(const IWidget* widget, const IWidget* container)
{
    if(!widget)
        return false;

    if(!container)
        return false;

    for(const IHierarchyNode* ancestor { widget->_parentWidget }; ancestor; ancestor = ancestor->GetParent())
    {
        if(container == dynamic_cast<const IWidget*>(ancestor))
            return true;
    }

    return false;
}

const RetroFuturaGUI::Window::SelectionCandidate* RetroFuturaGUI::Window::findFirstCandidate(const Window* inWindow) const
{
    Vector2 topLeft { std::numeric_limits<f32>::max() };

    for(const SelectionCandidate& candidate : _lastSelectionCandidates)
    {
        if(this != candidate._Group || !candidate._Widget || (inWindow && inWindow != candidate._Window))
            continue;

        if(!isWithinReach(candidate))
            continue;

        topLeft = Vector2::Minimum(topLeft, candidate._Min);
    }

    const SelectionCandidate* best { nullptr };
    f32 bestDistance { std::numeric_limits<f32>::max() };

    for(const SelectionCandidate& candidate : _lastSelectionCandidates)
    {
        if(this != candidate._Group || !candidate._Widget || (inWindow && inWindow != candidate._Window))
            continue;

        if(!isWithinReach(candidate))
            continue;

        const f32 distance { candidate._Min.GetDistance(topLeft) };

        if(distance >= bestDistance)
            continue;

        best = &candidate;
        bestDistance = distance;
    }

    return best;
}

const RetroFuturaGUI::Window::SelectionCandidate* RetroFuturaGUI::Window::findSelectedCandidate() const
{
    const IWidget* selected { _selectedWidget.Get() };

    if(!selected)
        return nullptr;

    const auto found { std::ranges::find_if(_lastSelectionCandidates, [this, selected](const SelectionCandidate& candidate) { return this == candidate._Group && selected == candidate._Widget.Get(); }) };

    if(_lastSelectionCandidates.end() == found)
        return nullptr;

    return &*found;
}

f32 RetroFuturaGUI::Window::getDistanceAcross(const Vector2& from, const Vector2& min, const Vector2& max, const Vector2& across)
{
    //To the rectangle's nearest edge: none while it spans the point, so a wide widget straight ahead wins over a nearer one off to the side (sideways counting double)
    const Vector2 nearest { Vector2::Clamp(from, min, max) };
    return std::abs((nearest - from).DotProduct(across));
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Window::getDirectionAxis(const SelectionDirection direction)
{
    switch(direction)
    {
        case SelectionDirection::Up:
            return Vector2(0.0f, -1.0f);
        case SelectionDirection::Down:
            return Vector2(0.0f, 1.0f);
        case SelectionDirection::Left:
            return Vector2(-1.0f, 0.0f);
        case SelectionDirection::Right:
            return Vector2(1.0f, 0.0f);
        default:
            return Vector2(0.0f);
    }
}

void RetroFuturaGUI::Window::widenLoneCandidates()
{
    for(SelectionCandidate& candidate : _lastSelectionCandidates)
    {
        if(!candidate._Prefab)
            continue;

        if(1 != std::ranges::count(_lastSelectionCandidates, candidate._Prefab, &SelectionCandidate::_Prefab))
            continue;

        candidate._Min = candidate._PrefabMin;
        candidate._Max = candidate._PrefabMax;
    }
}

void RetroFuturaGUI::Window::addSelectionCandidate(IWidget& widget, const Scene* scene, const SelectionArea& area, const IWidget* prefab, const SelectionArea& prefabArea, const SelectionView& view)
{
    //A world's widgets lie in the window of the view that shows them
    Surface* surface { EnvironmentView::redirectWindow(widget.GetParentWindow()) };
    Window* window { FromSurface(surface) };

    if(!window)
        return;

    if(window->IsBlockedByPopup())
        return;

    //A window in a tab gets its keys through its host, so its widgets belong to the host and its group
    Window* keyboardWindow { FromSurface(KeyboardWindowOf(surface)) };

    if(!keyboardWindow)
        return;

    Window* group { keyboardWindow->getDockRoot() };

    if(!group)
        return;

    //The window's own widgets first. Then its scenes in their order, and the scenes docked to an edge. Title bars last
    const auto sceneFound { std::ranges::find(window->_scenes, scene) };
    const u32
        sceneCount { static_cast<u32>(window->_scenes.size()) },
        scenePlace { window->_scenes.end() == sceneFound ? 0 : static_cast<u32>(std::distance(window->_scenes.begin(), sceneFound)) + 1 },
        priority { scene && scene->HasReservedEdge() ? sceneCount + scenePlace : scenePlace };

    const Vector2
        first { window->windowPointToScreen(area._Min) },
        second { window->windowPointToScreen(area._Max) },
        prefabFirst { window->windowPointToScreen(prefabArea._Min) },
        prefabSecond { window->windowPointToScreen(prefabArea._Max) };
    const SelectionCandidate candidate
    {
        ._Widget = WidgetReference<IWidget>(&widget),
        ._Group = group,
        ._Window = keyboardWindow,
        ._Priority = priority,
        ._Min = Vector2::Minimum(first, second),
        ._Max = Vector2::Maximum(first, second),
        ._Prefab = prefab,
        ._PrefabMin = Vector2::Minimum(prefabFirst, prefabSecond),
        ._PrefabMax = Vector2::Maximum(prefabFirst, prefabSecond),
        ._View = view
    };
    _selectionCandidates.push_back(candidate);
}

bool RetroFuturaGUI::Window::isSelectionShownOn(const IWidget& widget)
{
    return std::ranges::contains(_shownSelection, &widget, &WidgetReference<IWidget>::Get);
}

bool RetroFuturaGUI::Window::isSelectionShownInside(const IWidget& widget)
{
    return std::ranges::any_of(_shownSelection, [&widget](const WidgetReference<IWidget>& shown) { return &widget == shown.Get() || isInside(shown.Get(), &widget); });
}

RetroFuturaGUI::SelectionPress RetroFuturaGUI::Window::readSelectionPress(const IWidget& widget)
{
    return SelectionPress
    {
        ._IsStart = _isConfirmStart && isSelectionShownOn(widget),
        ._IsRelease = _isConfirmRelease && std::ranges::contains(_confirmedWidgets, &widget, &WidgetReference<IWidget>::Get)
    };
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Window::readSelectionMotion(const IWidget& widget)
{
    if(!isSelectionShownOn(widget))
        return Vector2(0.0f);

    const Vector2 keys { toMotion(PlatformBridge::Input::IsKeyDown(PB_KEY_UP), PlatformBridge::Input::IsKeyDown(PB_KEY_DOWN), PlatformBridge::Input::IsKeyDown(PB_KEY_LEFT), PlatformBridge::Input::IsKeyDown(PB_KEY_RIGHT)) };

    if(0.0f < keys.GetLength())
        return keys;

    //The first controller pushing somewhere gives it
    for(const PlatformBridge::Controller& controller : PlatformBridge::Controllers::GetControllers())
    {
        const Vector2 motion { readControllerMotion(controller) };

        if(0.0f < motion.GetLength())
            return motion;
    }

    return Vector2(0.0f);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Window::readControllerMotion(const PlatformBridge::Controller& controller)
{
    const u32 id { controller._Id };

    if(PlatformBridge::ControllerKind::WiiRemote == controller._Kind)
        return toMotion(PlatformBridge::Controllers::IsWiiRemoteButtonDown(id, PlatformBridge::WiiRemoteButton::DirectionalPadUp),
            PlatformBridge::Controllers::IsWiiRemoteButtonDown(id, PlatformBridge::WiiRemoteButton::DirectionalPadDown),
            PlatformBridge::Controllers::IsWiiRemoteButtonDown(id, PlatformBridge::WiiRemoteButton::DirectionalPadLeft),
            PlatformBridge::Controllers::IsWiiRemoteButtonDown(id, PlatformBridge::WiiRemoteButton::DirectionalPadRight));

    const Vector2 pad { toMotion(PlatformBridge::Controllers::IsButtonDown(id, PlatformBridge::ControllerButton::DirectionalPadUp),
        PlatformBridge::Controllers::IsButtonDown(id, PlatformBridge::ControllerButton::DirectionalPadDown),
        PlatformBridge::Controllers::IsButtonDown(id, PlatformBridge::ControllerButton::DirectionalPadLeft),
        PlatformBridge::Controllers::IsButtonDown(id, PlatformBridge::ControllerButton::DirectionalPadRight)) };

    if(0.0f < pad.GetLength())
        return pad;

    const Vector2 stick
    {
        controller._Axes[static_cast<uSize>(PlatformBridge::ControllerAxis::LeftStickX)],
        controller._Axes[static_cast<uSize>(PlatformBridge::ControllerAxis::LeftStickY)]
    };
    const f32 push { stick.GetLength() };

    if(_motionDeadZone >= push)
        return Vector2(0.0f);

    return stick.GetNormalized() * std::min((push - _motionDeadZone) / (1.0f - _motionDeadZone), 1.0f); //from 0 at the dead zone's edge.
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Window::toMotion(const bool up, const bool down, const bool left, const bool right)
{
    const Vector2 motion { static_cast<f32>(right) - static_cast<f32>(left), static_cast<f32>(up) - static_cast<f32>(down) };

    if(0.0f == motion.GetLength())
        return Vector2(0.0f);

    return motion.GetNormalized();
}

bool RetroFuturaGUI::Window::isPointerHidden()
{
    return InputDevice::Mouse != _foregroundInputDevice;
}