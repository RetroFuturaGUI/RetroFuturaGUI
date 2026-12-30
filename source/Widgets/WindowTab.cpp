#include "WindowTab.hpp"
#include "Surface.hpp"
#include "Window.hpp"
#include "PlatformBridge.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

RetroFuturaGUI::WindowTab::WindowTab(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : ITab(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::WindowTab;
    _previewTitle = std::make_unique<Text>(projection);
    applyTitleFont(_previewTitle.get());

    Window* host { GetHostWindow() };

    if(!host)
        return;

    host->_windowTabs.push_back(this);
}

RetroFuturaGUI::WindowTab::~WindowTab()
{
    //Every window becomes a free one again, where the content area was. No signals: whoever connected them may be gone already.
    const IntVector4 content { getContentScreenRect() };
    std::vector<Field> fields { std::move(_fields) };
    _fields.clear();
    _selectedItem = nullptr;
    _pressedItem = nullptr;

    for(Field& field : fields)
    {
        Window* window { static_cast<Window*>(field._Item) };

        if(!window)
            continue;

        window->leaveTab(content.GetXY());
    }

    Window* host { GetHostWindow() };

    if(!host)
        return;

    std::erase(host->_windowTabs, this);
}

void RetroFuturaGUI::WindowTab::Draw()
{
    syncTitles(); //again, since a widget after this WindowTab may have renamed a window
    syncFieldRects(); //again, since the pointer may have moved, closed or added a field since
    syncDropPreview();
    _background.Draw();
    _border.Draw();
    drawFields();
    drawDropPreview();
    drawSelectedWindow();
}

bool RetroFuturaGUI::WindowTab::AddWindow(Window* window)
{
    return InsertWindow(window, _fields.size());
}

bool RetroFuturaGUI::WindowTab::InsertWindow(Window* window, const uSize index)
{
    if(!window)
        return false;

    if(_kNoField != indexOf(window))
        return false;

    if(!window->enterTab(this))
        return false;

    //A window dropped on the strip takes its field from where the preview showed, and moves into its slot from there
    const uSize place { insertField(window, window->GetWindowTitle(), index) };
    _fields[place]._Shown.Jump(_previewShown.Get());
    _fields[place]._HasShown = _isPreviewShown;

    _onWindowAdded.Emit(window);
    _onWindowAddedAsync.EmitAsync(window);
    SelectWindow(window, true);
    return true;
}

bool RetroFuturaGUI::WindowTab::RemoveWindow(Window* window)
{
    if(!window)
        return false;

    const uSize index { indexOf(window) };

    if(_kNoField == index)
        return false;

    //It stays where its content was
    const IntVector4 content { getContentScreenRect() };

    if(eraseField(index))
        reselectAfterErase(index);

    window->leaveTab(content.GetXY());
    _onWindowRemoved.Emit(window);
    _onWindowRemovedAsync.EmitAsync(window);
    return true;
}

void RetroFuturaGUI::WindowTab::SelectWindow(Window* window, const bool emitSignal)
{
    const uSize index { indexOf(window) };

    if(_kNoField == index)
        return;

    selectField(index, emitSignal);
}

RetroFuturaGUI::Window* RetroFuturaGUI::WindowTab::GetSelectedWindow() const
{
    return static_cast<Window*>(_selectedItem);
}

RetroFuturaGUI::Window* RetroFuturaGUI::WindowTab::GetWindow(const uSize index) const
{
    return windowOf(index);
}

uSize RetroFuturaGUI::WindowTab::GetWindowCount() const
{
    return _fields.size();
}

RetroFuturaGUI::Window* RetroFuturaGUI::WindowTab::GetHostWindow() const
{
    return Window::FromSurface(_parentWindow);
}

void RetroFuturaGUI::WindowTab::Connect_OnSelectionChanged(const typename Signal<Window*>::Slot& slot, const bool async)
{
    if(async)
        _onSelectionChangedAsync.Connect(slot);
    else
        _onSelectionChanged.Connect(slot);
}

void RetroFuturaGUI::WindowTab::Disconnect_OnSelectionChanged(const typename Signal<Window*>::Slot& slot)
{
    _onSelectionChanged.Disconnect(slot);
    _onSelectionChangedAsync.Disconnect(slot);
}

void RetroFuturaGUI::WindowTab::Connect_OnWindowAdded(const typename Signal<Window*>::Slot& slot, const bool async)
{
    if(async)
        _onWindowAddedAsync.Connect(slot);
    else
        _onWindowAdded.Connect(slot);
}

void RetroFuturaGUI::WindowTab::Disconnect_OnWindowAdded(const typename Signal<Window*>::Slot& slot)
{
    _onWindowAdded.Disconnect(slot);
    _onWindowAddedAsync.Disconnect(slot);
}

void RetroFuturaGUI::WindowTab::Connect_OnWindowRemoved(const typename Signal<Window*>::Slot& slot, const bool async)
{
    if(async)
        _onWindowRemovedAsync.Connect(slot);
    else
        _onWindowRemoved.Connect(slot);
}

void RetroFuturaGUI::WindowTab::Disconnect_OnWindowRemoved(const typename Signal<Window*>::Slot& slot)
{
    _onWindowRemoved.Disconnect(slot);
    _onWindowRemovedAsync.Disconnect(slot);
}

void RetroFuturaGUI::WindowTab::interact()
{
    _isShown = true;
    syncTitles();
    syncFieldRects(); //the pointer meets the fields where they are drawn
    syncDropPreview();
    followPointer();
    followKeys(); //before the selected window takes the input, so a switch shows at once.
    interactSelectedWindow();
}

void RetroFuturaGUI::WindowTab::followKeys()
{
    const Window* host { GetHostWindow() };

    if(!host)
        return;

    Surface* hostSurface { host->GetSurface() };

    if(!hostSurface)
        return;

    //Only the focused window's tabs switch; it takes the keys once it is focused, its text boxes' keys arrive there anyway
    if(!hostSurface->IsFocused() || !_isEnabledFlag)
    {
        _hasKeyboard = false;
        return;
    }

    if(!_hasKeyboard)
    {
        host->TakeKeyboardInput();
        _hasKeyboard = true;
    }

    if(2 > _fields.size())
        return;

    const bool
        isControlHeld { PlatformBridge::Input::IsKeyDown(PB_KEY_CONTROL_L) || PlatformBridge::Input::IsKeyDown(PB_KEY_CONTROL_R) },
        isShiftHeld { PlatformBridge::Input::IsKeyDown(PB_KEY_SHIFT_L) || PlatformBridge::Input::IsKeyDown(PB_KEY_SHIFT_R) };

    if(!isControlHeld)
        return;

    //This frame's strokes, the system's key repeat included, so a held combination keeps cycling
    const i64
        tabStrokes { static_cast<i64>(PlatformBridge::Input::GetKeyStrokeCount(PB_KEY_TAB)) },
        steps { (isShiftHeld ? -tabStrokes : tabStrokes)
            + static_cast<i64>(PlatformBridge::Input::GetKeyStrokeCount(PB_KEY_PAGE_DOWN))
            - static_cast<i64>(PlatformBridge::Input::GetKeyStrokeCount(PB_KEY_PAGE_UP)) };

    if(0 == steps)
        return;

    const uSize selected { indexOf(_selectedItem) };

    if(_kNoField == selected)
        return;

    const i64
        count { static_cast<i64>(_fields.size()) },
        next { ((static_cast<i64>(selected) + steps) % count + count) % count }; //wrapping around both ways
    selectField(static_cast<uSize>(next), true);
}

void RetroFuturaGUI::WindowTab::interactSelectedWindow()
{
    Window* selectedWindow { GetSelectedWindow() };

    if(!selectedWindow)
        return;

    const ScreenRect area { getContentArea() };

    if(1.0f > area._Extent._X || 1.0f > area._Extent._Y)
        return;

    const IntVector4 screen { getContentScreenRect() };
    const Matrix4& frame { Shader::GetDrawFrame() };
    const Window::TabPlacement placement
    {
        ._ContentArea = area,
        ._ScreenPosition = screen.GetXY(),
        ._CornerRadii = _contentCornerRadii,
        ._HostView = _projection.GetProjectionMatrix() * frame,
        ._Depth = _position._Z,
        ._IsFlat = !isTurnedIn(frame)
    };
    selectedWindow->interactInHost(placement); //nothing of this WindowTab is used after it: the window's widgets may take it out
}

bool RetroFuturaGUI::WindowTab::isPullingOut(const uSize index, const Vector2& point) const
{
    const Vector4 strip { getStripRect() };
    const f32 fontSize { _titleFontSize };

    //Above or below the strip. A long sideways drag raises the threshold, so reordering doesn't pull a field out by accident.
    const f32
        verticalThreshold { _pullOutDistance * fontSize + std::clamp((_sidewaysTravel - 2.0f * fontSize) * 0.2f, 0.0f, 4.0f * fontSize) }, //ImGui's numbers
        outsideStrip { std::max(strip._Y - point._Y, point._Y - (strip._Y + strip._W)) };

    if(outsideStrip >= verticalThreshold)
        return true;

    //Past the first or the last field
    const f32 pastEndThreshold { _pullOutPastEndDistance * fontSize };

    if(0 == index && slotRect(0)._X - point._X > pastEndThreshold)
        return true;

    const Vector4 last { slotRect(_fields.size() - 1) };
    return _fields.size() - 1 == index && point._X - (last._X + last._Z) > pastEndThreshold;
}

void RetroFuturaGUI::WindowTab::pullOut(const uSize index, const Vector2& point)
{
    Window* window { windowOf(index) };

    if(!window)
        return;

    //The cursor holds the window where it held the field, so the window's top-left lands where the field's was. Never past its
    //right edge, though, when the field was wider than the window.
    const i32 widest { std::max(window->_untabbedSize._X - 1, 0) };
    const IntVector2
        grabPoint { std::min(static_cast<i32>(std::lround(_grabOffset._X)), widest), static_cast<i32>(std::lround(_grabOffset._Y)) },
        position { toScreen(point) - grabPoint };

    _pressedItem = nullptr;
    _isDraggingField = false;

    if(eraseField(index))
        reselectAfterErase(index);

    window->leaveTab(position);
    window->beginCursorDrag(grabPoint);
    _onWindowRemoved.Emit(window);
    _onWindowRemovedAsync.EmitAsync(window);
}

RetroFuturaGUI::Window* RetroFuturaGUI::WindowTab::windowOf(const uSize index) const
{
    if(index >= _fields.size())
        return nullptr;

    return static_cast<Window*>(_fields[index]._Item);
}

RetroFuturaGUI::ScreenRect RetroFuturaGUI::WindowTab::getContentArea() const
{
    const Vector4 content { getContentRect() };
    return ScreenRect { ._Origin = content.GetXY(), ._Extent = content.GetZW() };
}

void RetroFuturaGUI::WindowTab::syncDropPreview()
{
    if(!_showsDropPreview)
    {
        _isPreviewShown = false;
        return;
    }

    scrollSlotIntoView(_previewSlot); //kept in view while the fields don't fit, so it also scrolls the strip toward its ends

    const Transition transition { Transitions::Resolve(_transitionSettings, TransitionProperty::Position) };
    const Vector4 slot { slotRect(_previewSlot) };
    const Vector2 target { slot._X, slot._Z };

    //The preview field opens from nothing where it will stand, while the others narrow to make room
    if(!_isPreviewShown)
    {
        _previewShown.Jump(Vector2(slot._X, 0.0f));
        _isPreviewShown = true;
    }

    if(target == _previewShown.GetTarget())
        return;

    _previewShown.Set(target, transition);
}

bool RetroFuturaGUI::WindowTab::isTurnedIn(const Matrix4& frame) const
{
    if(Matrix4() != frame)
        return true;

    const Window* host { GetHostWindow() };

    if(!host)
        return false;

    if(!host->_projection)
        return false;

    return host->_projection->GetProjectionMatrix() != _projection.GetProjectionMatrix(); //an Environment's own view, say
}

RetroFuturaGUI::IntVector2 RetroFuturaGUI::WindowTab::toScreen(const Vector2& point) const
{
    const Window* host { GetHostWindow() };

    //Turned, the point shows where the view through the frame takes it
    if(host && isTurnedIn(getFrame()))
    {
        const Vector4 clip { _projection.GetProjectionMatrix() * getFrame() * Vector4(point, _position._Z, 1.0f) };

        if(0.0f < clip._W)
            return host->windowPointToScreen((clip.GetXY() / clip._W * 0.5f + 0.5f) * _projection.GetResolution());
    }

    //consider OPenGL-style window coordinates (bottom-left is 0,0)
    const IntVector2 local { static_cast<i32>(std::lround(point._X)), static_cast<i32>(std::lround(_projection.GetResolution()._Y - point._Y)) };

    if(!_parentWindow)
        return local;

    IntVector2 windowPosition { 0 };
    _parentWindow->GetPosition(windowPosition._X, windowPosition._Y);
    return windowPosition + local;
}

void RetroFuturaGUI::WindowTab::drawSelectedWindow()
{
    Window* selectedWindow { GetSelectedWindow() };

    if(!selectedWindow)
        return;

    const ScreenRect area { getContentArea() };

    if(1.0f > area._Extent._X || 1.0f > area._Extent._Y)
        return;

    const IntVector4 screen { getContentScreenRect() };
    const Matrix4& frame { Shader::GetDrawFrame() };
    const Window::TabPlacement placement
    {
        ._ContentArea = area,
        ._ScreenPosition = screen.GetXY(),
        ._CornerRadii = _contentCornerRadii,
        ._HostView = _projection.GetProjectionMatrix() * frame,
        ._Depth = _position._Z,
        ._IsFlat = !isTurnedIn(frame)
    };
    selectedWindow->drawInHost(placement); //nothing of this WindowTab is used after it: the window's widgets may take it out
}

void RetroFuturaGUI::WindowTab::drawDropPreview()
{
    if(!_showsDropPreview)
        return;

    Vector4 rect { slotRect(_previewSlot) };

    if(!isInFieldArea(rect))
        return;

    const Vector2 shown { _previewShown.Get() };
    rect._X = shown._X;
    rect._Z = shown._Y;

    //See-through, since the window isn't in yet: the selected field's look at half its opacity. Copies, since the title only points at the colors it draws
    std::vector<Vector4>
        background { _fieldStyle.GetBackground().GetShownColors(ColorState::Selected) },
        titleColors { _titleColors._Enabled };

    for(Vector4& color : background)
        color._A *= 0.5f;

    for(Vector4& color : titleColors)
        color._A *= 0.6f;

    const f32 z { _position._Z + _zStep * 2.0f };
    _previewFieldStyle.GetBackground().SetColors(background, ColorState::Enabled);
    _previewFieldStyle.GetBackground().SetCornerRadii(_fieldStyle.GetBackground().GetCornerRadii());
    _previewFieldStyle.GetBorder().SetColors(_fieldStyle.GetBorder().GetShownColors(ColorState::Selected), ColorState::Enabled);
    _previewFieldStyle.GetBorder().SetCornerRadii(_fieldStyle.GetBorder().GetCornerRadii());
    _previewFieldStyle.GetBorder().SetWidth(_fieldStyle.GetBorder().GetWidth());
    drawFieldShape(rect, z, _previewFieldStyle, ColorState::Enabled);
    drawTitle(_previewTitle.get(), rect, z + _zStep, titleColors);
}

void RetroFuturaGUI::WindowTab::syncTitles()
{
    for(uSize index { 0 }; index < _fields.size(); ++index)
    {
        const Window* window { windowOf(index) };

        if(!window)
            continue;

        setFieldTitle(index, window->GetWindowTitle()); //laid out again only when it changed
    }
}

void RetroFuturaGUI::WindowTab::fieldSelected(IHierarchyNode* item, const bool emitSignal)
{
    Window* window { static_cast<Window*>(item) };

    if(!window)
        return;

    window->_ignoreHeldPress = true; //the press that selected it may still be down, and isn't a click on what lies under it
    Window::markLayoutChanged(); //the layout file keeps which tab shows

    if(!emitSignal)
        return;

    _onSelectionChanged.Emit(window);
    _onSelectionChangedAsync.EmitAsync(window);
}

void RetroFuturaGUI::WindowTab::selectionCleared()
{
    _onSelectionChanged.Emit(nullptr);
    _onSelectionChangedAsync.EmitAsync(nullptr);
}

void RetroFuturaGUI::WindowTab::closeField(const uSize index)
{
    const Window* window { windowOf(index) };

    if(!window)
        return;

    Surface* surface { window->GetSurface() };

    if(!surface)
        return;

    surface->SetShouldClose(true);
}

bool RetroFuturaGUI::WindowTab::dragsOutOfStrip(const uSize index, const Vector2& point)
{
    if(!isPullingOut(index, point))
        return false;

    pullOut(index, point);
    return true;
}

void RetroFuturaGUI::WindowTab::fieldsReordered()
{
    Window::markLayoutChanged(); //the layout file keeps the tabs' order
}

uSize RetroFuturaGUI::WindowTab::getSlotCount() const
{
    return _showsDropPreview ? _fields.size() + 1 : _fields.size();
}

uSize RetroFuturaGUI::WindowTab::getFieldSlot(const uSize index) const
{
    return _showsDropPreview && index >= _previewSlot ? index + 1 : index;
}

void RetroFuturaGUI::WindowTab::titleFontChanged()
{
    applyTitleFont(_previewTitle.get());
}

bool RetroFuturaGUI::WindowTab::isStripUnder(const IntVector2& screenPoint) const
{
    if(!_isShown)
        return false;

    if(!_isEnabledFlag)
        return false;

    if(!_parentWindow)
        return false;

    return contains(getStripRect(), fromScreen(screenPoint));
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::WindowTab::fromScreen(const IntVector2& screenPoint) const
{
    const Window* host { GetHostWindow() };

    //Turned, where the view through the point meets the untilted strip. Far off when it is seen edge-on
    if(host && isTurnedIn(getFrame()))
        return toOwnLayoutPoint(host->screenToWindowPoint(screenPoint)).value_or(Vector2(std::numeric_limits<f32>::lowest()));

    IntVector2 windowPosition { 0 };

    if(_parentWindow)
        _parentWindow->GetPosition(windowPosition._X, windowPosition._Y);

    const IntVector2 local { screenPoint - windowPosition };
    return Vector2(static_cast<f32>(local._X), _projection.GetResolution()._Y - static_cast<f32>(local._Y));
}

uSize RetroFuturaGUI::WindowTab::dropSlotAt(const IntVector2& screenPoint) const
{
    //The slot whose stretch, with half the spacing on either side, the cursor lies over, as the strip is drawn now
    const f32
        x { fromScreen(screenPoint)._X },
        step { getFieldWidth() + _fieldSpacing },
        first { slotRect(0)._X - _fieldSpacing * 0.5f };

    if(0.0f >= step || x <= first)
        return 0;

    return std::min(static_cast<uSize>((x - first) / step), _fields.size());
}

RetroFuturaGUI::IntVector4 RetroFuturaGUI::WindowTab::getContentScreenRect() const
{
    const ScreenRect area { getContentArea() };

    //Turned, the box around its corners as they show
    if(isTurnedIn(getFrame()))
    {
        IntVector2
            low { std::numeric_limits<i32>::max() },
            high { std::numeric_limits<i32>::lowest() };

        for(const Vector2 corner : { area._Origin, area._Origin + Vector2(area._Extent._X, 0.0f), area._Origin + area._Extent, area._Origin + Vector2(0.0f, area._Extent._Y) })
        {
            const IntVector2 shown { toScreen(corner) };
            low = IntVector2::Minimum(low, shown);
            high = IntVector2::Maximum(high, shown);
        }

        return IntVector4(low, IntVector2::Maximum(high - low, IntVector2(1)));
    }

    const IntVector2 topLeft { toScreen(Vector2(area._Origin._X, area._Origin._Y + area._Extent._Y)) };
    return IntVector4
    (
        topLeft._X,
        topLeft._Y,
        std::max(static_cast<i32>(std::lround(area._Extent._X)), 1),
        std::max(static_cast<i32>(std::lround(area._Extent._Y)), 1)
    );
}

void RetroFuturaGUI::WindowTab::showDropPreview(std::string_view title, const uSize slot)
{
    _showsDropPreview = true;
    _previewSlot = std::min(slot, _fields.size());

    if(!_previewTitle)
        return;

    if(_previewTitle->GetTextUTF8() == title)
        return;

    _previewTitle->SetTextUTF8(title);
}

void RetroFuturaGUI::WindowTab::hideDropPreview()
{
    _showsDropPreview = false;
}
