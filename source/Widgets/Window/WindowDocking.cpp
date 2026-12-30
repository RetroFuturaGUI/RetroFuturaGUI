#include "Window.hpp"
#include "WindowTab.hpp"
#include <algorithm>
#include <cmath>

bool RetroFuturaGUI::Window::DockWindow(Window* window, const DockEdge edge)
{
    return dockWindowAt(window, edge, dockedWindows(edge).size());
}

void RetroFuturaGUI::Window::Undock()
{
    leaveDockHost();
    releaseDockedWindows();

    if(!_tabHost)
        return;

    _tabHost->RemoveWindow(this); //a free window again, where the tab's content was
}

bool RetroFuturaGUI::Window::IsDocked() const
{
    return _dockHost != nullptr
        || !_topDockedWindows.empty()
        || !_rightDockedWindows.empty()
        || !_bottomDockedWindows.empty()
        || !_leftDockedWindows.empty();
}

namespace
{
    constexpr std::array GapEdges { RetroFuturaGUI::DockEdge::Top, RetroFuturaGUI::DockEdge::Right, RetroFuturaGUI::DockEdge::Bottom, RetroFuturaGUI::DockEdge::Left };
}

void RetroFuturaGUI::Window::SetDockingPadding(const f32 padding)
{
    Window* root { getDockRoot() };
    std::vector<EdgeGaps> before {};
    root->collectEdgeGaps(before);
    _dockingPadding = std::max(padding, 0.0f);

    for(const EdgeGaps& gaps : before)
        gaps._Window->shareGapChanges(gaps._Gaps);

    root->layoutDockedWindows();
}

void RetroFuturaGUI::Window::collectEdgeGaps(std::vector<EdgeGaps>& gaps)
{
    EdgeGaps own { ._Window = this };

    for(uSize edge { 0 }; edge < GapEdges.size(); ++edge)
        own._Gaps[edge] = edgeGap(GapEdges[edge], nullptr);

    gaps.push_back(own);

    for(const DockEdge edge : GapEdges)
        for(Window* window : dockedWindows(edge))
            if(window)
                window->collectEdgeGaps(gaps);
}

void RetroFuturaGUI::Window::shareGapChanges(const std::array<i32, 4>& before)
{
    for(uSize index { 0 }; index < GapEdges.size(); ++index)
    {
        const DockEdge edge { GapEdges[index] };
        const std::list<Window*>& docked { dockedWindows(edge) };

        if(docked.empty())
            continue;

        const i32 change { edgeGap(edge, nullptr) - before[index] };

        if(0 == change)
            continue;

        //This window's half, the docked windows' the rest, so an odd change still adds up to it
        const i32 ownShare { change / 2 };
        giveUpSpan(edge, ownShare, true);

        for(Window* window : docked)
            if(window)
                window->giveUpSpan(oppositeEdge(edge), change - ownShare, false);
    }
}

void RetroFuturaGUI::Window::giveUpSpan(const DockEdge edge, const i32 amount, const bool keepsOpposite)
{
    if(!_window)
        return;

    if(0 == amount)
        return;

    if(isMinimizedOrMaximized())
        return; //its size can't change now

    const DockRect rect { getDockingRect() };
    const bool acrossWidth { DockEdge::Left == edge || DockEdge::Right == edge };
    const i32
        span { acrossWidth ? rect._Size._X : rect._Size._Y },
        given { span - std::max(span - amount, _minWindowSpan) }; //a gap that shrinks gives space back the same way

    IntVector2
        position { rect._Position },
        size { rect._Size };

    if(acrossWidth)
        size._X -= given;
    else
        size._Y -= given;

    //The left or top edge moves in toward the gap, the right or bottom one stays
    if(keepsOpposite && DockEdge::Left == edge)
        position._X += given;

    if(keepsOpposite && DockEdge::Top == edge)
        position._Y += given;

    requestGeometry(position, size);
}

f32 RetroFuturaGUI::Window::GetDockingPadding() const
{
    return _dockingPadding;
}

void RetroFuturaGUI::Window::EnableSquaredCornersWhenDocked(const bool enable)
{
    _noCornerRadiiWhenDocked = enable;
}

bool RetroFuturaGUI::Window::AreCornersSquaredWhenDocked()
{
    return _noCornerRadiiWhenDocked;
}

std::list<RetroFuturaGUI::Window*>& RetroFuturaGUI::Window::dockedWindows(const DockEdge edge)
{
    return const_cast<std::list<Window*>&>(std::as_const(*this).dockedWindows(edge));
}

const std::list<RetroFuturaGUI::Window*>& RetroFuturaGUI::Window::dockedWindows(const DockEdge edge) const
{
    switch(edge)
    {
        case DockEdge::Right:
            return _rightDockedWindows;
        case DockEdge::Bottom:
            return _bottomDockedWindows;
        case DockEdge::Left:
            return _leftDockedWindows;
        default:
            return _topDockedWindows;
    }
}

RetroFuturaGUI::Window* RetroFuturaGUI::Window::getDockRoot()
{
    Window* root { this };

    while(root->_dockHost)
        root = root->_dockHost;

    return root;
}

bool RetroFuturaGUI::Window::isDockedTo(const Window* window) const
{
    for(const Window* host { _dockHost }; host; host = host->_dockHost)
    {
        if(host == window)
            return true;
    }

    return false;
}

bool RetroFuturaGUI::Window::dockWindowAt(Window* window, const DockEdge edge, const uSize index)
{
    if(!window)
        return false;

    if(!window->_window)
        return false;

    if(window == this)
        return false;

    //Docking previews and popups never dock
    if(WindowRole::Normal != _role || WindowRole::Normal != window->_role)
        return false;

    if(IsInTab() || window->IsInTab())
        return false;

    //A window has one host at most, the window whose edge sets its length and position, and never one docked to it, so every
    //group stays a tree. It can still border more windows: the ones docked to its own edges, and its neighbors on the host's edge.
    if(window->_dockHost)
        return false;

    if(isDockedTo(window))
        return false;

    IntVector2 size { 0 };
    window->_window->GetSize(size._X, size._Y);

    window->_dockHost = this;
    window->_dockHostEdge = edge;
    //The length this window's edge takes over, so undocking can give it back
    window->_undockedLength = DockEdge::Left == edge || DockEdge::Right == edge ? size._Y : size._X;

    std::list<Window*>& docked { dockedWindows(edge) };
    docked.insert(std::next(docked.begin(), static_cast<i64>(std::min(index, docked.size()))), window);

    layoutDockedWindows();
    markLayoutChanged();
    return true;
}

void RetroFuturaGUI::Window::leaveDockHost()
{
    if(!_dockHost)
        return;

    Window* host { _dockHost };
    host->dockedWindows(_dockHostEdge).remove(this);
    _dockHost = nullptr;
    restoreUndockedLength();
    host->layoutDockedWindows(); //The windows left on that edge share all of it again, so they grow into the gap
    markLayoutChanged();
}

void RetroFuturaGUI::Window::releaseDockedWindows()
{
    for(const DockEdge edge : { DockEdge::Top, DockEdge::Right, DockEdge::Bottom, DockEdge::Left })
    {
        std::list<Window*>& docked { dockedWindows(edge) };

        for(Window* window : docked)
        {
            if(!window)
                continue;

            window->_dockHost = nullptr;
            window->restoreUndockedLength();
        }

        docked.clear();
    }
}

void RetroFuturaGUI::Window::restoreUndockedLength()
{
    if(!_window)
        return;

    //Minimized or maximized its size can't change now, so it gets the length once it is restored (followMinimize)
    if(0 < _undockedLength && isMinimizedOrMaximized())
    {
        _isUndockedLengthPending = true;
        return;
    }

    const i32 length { _undockedLength };
    _undockedLength = 0;
    _isUndockedLengthPending = false;

    if(0 >= length)
        return;

    IntVector2 size { 0 };
    _window->GetSize(size._X, size._Y);

    if(DockEdge::Left == _dockHostEdge || DockEdge::Right == _dockHostEdge)
        size._Y = length;
    else
        size._X = length;

    _window->SetSize(size._X, size._Y);
}

void RetroFuturaGUI::Window::layoutDockedWindows()
{
    if(!_window)
        return;

    //Its docked windows stay where they are rather than stacking off screen or over it, until it is restored
    if(isMinimizedOrMaximized())
    {
        _dockingLayoutPending = true;
        return;
    }

    const DockRect host { getDockingRect() };
    _dockedPosition = host._Position;
    _dockedSize = host._Size;

    for(const DockEdge edge : { DockEdge::Top, DockEdge::Right, DockEdge::Bottom, DockEdge::Left })
    {
        const std::list<Window*>& docked { dockedWindows(edge) };
        const uSize count { docked.size() };
        const i32 gap { edgeGap(edge, nullptr) };
        uSize index { 0 };

        for(Window* window : docked)
        {
            const uSize slot { index };
            ++index;

            if(!window)
                continue;

            if(!window->_window)
                continue;

            const DockRect placed { dockSlot(host, edge, slot, count, window->dockDepth(edge), gap) };

            //A window being dragged is moved by its drag, which carried the group here
            if(window->_isDragged)
            {
                window->_dockedPosition = placed._Position;
                window->_dockedSize = placed._Size;
            }
            else
                window->setDockedGeometry(placed._Position, placed._Size);

            window->layoutDockedWindows();
        }
    }
}

void RetroFuturaGUI::Window::setDockedGeometry(const IntVector2& position, const IntVector2& size)
{
    if(!_window)
        return;

    if(isMinimizedOrMaximized())
    {
        _dockingLayoutPending = true;
        return;
    }

    requestGeometry(position, size);
    _dockedPosition = position;
    _dockedSize = size;
}

void RetroFuturaGUI::Window::requestGeometry(const IntVector2& position, const IntVector2& size)
{
    if(!_window)
        return;

    const DockRect current { getScreenRect() };

    if(position == current._Position && size == current._Size)
    {
        _awaitedFrames = 0; //there already
        return;
    }

    if(size != current._Size)
        _window->SetSize(size._X, size._Y);

    if(position != current._Position)
        _window->SetPosition(position._X, position._Y);

    _awaitedPosition = position;
    _awaitedSize = size;
    _awaitedFrames = _maxAwaitedFrames;
}

bool RetroFuturaGUI::Window::isAwaitingGeometry(const DockRect& reported)
{
    if(0 == _awaitedFrames)
        return false;

    if(reported._Position == _awaitedPosition && reported._Size == _awaitedSize)
    {
        _awaitedFrames = 0;
        return false;
    }

    --_awaitedFrames;
    return 0 < _awaitedFrames;
}

RetroFuturaGUI::Window::DockRect RetroFuturaGUI::Window::getDockingRect() const
{
    if(0 == _awaitedFrames)
        return getScreenRect();

    return DockRect { ._Position = _awaitedPosition, ._Size = _awaitedSize };
}

void RetroFuturaGUI::Window::followDocking()
{
    if(!_window)
        return;

    if(!IsDocked())
        return;

    if(isMinimizedOrMaximized())
        return;

    Window* root { getDockRoot() };

    if(_dockingLayoutPending)
    {
        _dockingLayoutPending = false;
        root->layoutDockedWindows();
        return;
    }

    const DockRect reported { getScreenRect() };
    const IntVector2
        position { reported._Position },
        size { reported._Size };

    //The system hasn't yet moved it where the docking asked, so the old place it still reports is no one's move
    if(isAwaitingGeometry(reported))
        return;

    if(position == _dockedPosition && size == _dockedSize)
        return;

    //Moved or resized by something other than the docking layout: a window bar drag, an edge drag or the system. A docked
    //window that was moved, not resized, carries its group along, so the root moves by as much and the layout then places
    //every other window around it. A resize moves nothing: the layout already puts a resized window where its new size goes.
    if(root != this && size == _dockedSize)
    {
        //A minimized or maximized root can't move
        if(root->isMinimizedOrMaximized())
        {
            _dockedPosition = position;
            root->_dockingLayoutPending = true;
            return;
        }

        if(!root->_window)
            return;

        //From where the root is going, which the system may not report yet while an earlier shift is on its way
        const IntVector2 shift { position - _dockedPosition };
        const DockRect rootRect { root->getDockingRect() };
        root->requestGeometry(rootRect._Position + shift, rootRect._Size);
    }

    root->layoutDockedWindows();
}

bool RetroFuturaGUI::Window::isMinimizedOrMaximized() const
{
    if(!_window)
        return false;

    return _window->IsMinimized() || _window->IsMaximized();
}

RetroFuturaGUI::Window::DockRect RetroFuturaGUI::Window::getScreenRect() const
{
    DockRect rect {};

    if(!_window)
        return rect;

    _window->GetPosition(rect._Position._X, rect._Position._Y);
    _window->GetSize(rect._Size._X, rect._Size._Y);
    return rect;
}

i32 RetroFuturaGUI::Window::edgeGap(const DockEdge edge, const Window* joining) const
{
    f32 padding { _dockingPadding };

    for(const Window* window : dockedWindows(edge))
    {
        if(!window)
            continue;

        padding = std::max(padding, window->_dockingPadding);
    }

    if(!joining)
        return static_cast<i32>(std::lround(padding));

    return static_cast<i32>(std::lround(std::max(padding, joining->_dockingPadding)));
}

i32 RetroFuturaGUI::Window::dockDepth(const DockEdge edge) const
{
    const DockRect rect { getDockingRect() };
    return DockEdge::Left == edge || DockEdge::Right == edge ? rect._Size._X : rect._Size._Y;
}

RetroFuturaGUI::Window::DockRect RetroFuturaGUI::Window::dockSlot(const DockRect& host, const DockEdge edge, const uSize index, const uSize count, const i32 depth, const i32 gap) const
{
    //The windows on an edge share its whole length, minus the gaps between them, and keep their own depth away from it
    const bool alongHeight { DockEdge::Left == edge || DockEdge::Right == edge };
    const i32
        edgeLength { alongHeight ? host._Size._Y : host._Size._X }, //Screen coordinates, so y runs downward
        windowCount { std::max(static_cast<i32>(count), 1) },
        slot { static_cast<i32>(index) },
        share { (edgeLength - gap * (windowCount - 1)) / windowCount },
        offset { slot * (share + gap) },
        //The last one takes what the division left over
        length { std::max(windowCount - 1 == slot ? edgeLength - offset : share, _minWindowSpan) };

    switch(edge)
    {
        case DockEdge::Top:
            return DockRect { ._Position = host._Position + IntVector2(offset, -gap - depth), ._Size = IntVector2(length, depth) };
        case DockEdge::Right:
            return DockRect { ._Position = host._Position + IntVector2(host._Size._X + gap, offset), ._Size = IntVector2(depth, length) };
        case DockEdge::Bottom:
            return DockRect { ._Position = host._Position + IntVector2(offset, host._Size._Y + gap), ._Size = IntVector2(length, depth) };
        default:
            return DockRect { ._Position = host._Position + IntVector2(-gap - depth, offset), ._Size = IntVector2(depth, length) };
    }
}

std::array<bool, 4> RetroFuturaGUI::Window::getSquaredCorners() const
{
    std::array<bool, 4> squared {};

    for(const DockEdge edge : { DockEdge::Top, DockEdge::Right, DockEdge::Bottom, DockEdge::Left })
    {
        if(dockedWindows(edge).empty())
            continue;

        squareEdgeCorners(squared, edge);
    }

    if(!_dockHost)
        return squared;

    //The edge facing the host lies against it from end to end
    squareEdgeCorners(squared, oppositeEdge(_dockHostEdge));

    //Neighbors on the same edge of the host sit before and after this window, across the docking padding
    const std::list<Window*>& neighbors { _dockHost->dockedWindows(_dockHostEdge) };
    const bool alongHeight { DockEdge::Left == _dockHostEdge || DockEdge::Right == _dockHostEdge };

    if(neighbors.front() != this)
        squareEdgeCorners(squared, alongHeight ? DockEdge::Top : DockEdge::Left);

    if(neighbors.back() != this)
        squareEdgeCorners(squared, alongHeight ? DockEdge::Bottom : DockEdge::Right);

    return squared;
}

void RetroFuturaGUI::Window::squareEdgeCorners(std::array<bool, 4>& squared, const DockEdge edge)
{
    switch(edge)
    {
        case DockEdge::Top:
            squared[0] = true;
            squared[1] = true;
        break;
        case DockEdge::Right:
            squared[1] = true;
            squared[2] = true;
        break;
        case DockEdge::Bottom:
            squared[2] = true;
            squared[3] = true;
        break;
        case DockEdge::Left:
            squared[3] = true;
            squared[0] = true;
        break;
        default:
        break;
    }
}

RetroFuturaGUI::DockEdge RetroFuturaGUI::Window::oppositeEdge(const DockEdge edge)
{
    switch(edge)
    {
        case DockEdge::Top:
            return DockEdge::Bottom;
        case DockEdge::Right:
            return DockEdge::Left;
        case DockEdge::Bottom:
            return DockEdge::Top;
        default:
            return DockEdge::Right;
    }
}

void RetroFuturaGUI::Window::followMinimize()
{
    if(!_window)
        return;

    if(WindowRole::Normal != _role)
        return;

    const bool
        isMinimized { _window->IsMinimized() },
        wasMinimized { _wasMinimizedInGroup };
    _wasMinimizedInGroup = isMinimized;

    //Minimized, it leaves its group. The windows beside it close the gap, and the windows docked to it stay where they are
    if(isMinimized && !wasMinimized && IsDocked() && !IsInTab())
    {
        Undock();
        markLayoutChanged();
        return;
    }

    //Back on screen as a free window, with the length it had before it was docked
    if(_isUndockedLengthPending && !IsDocked() && !isMinimizedOrMaximized())
        restoreUndockedLength();
}