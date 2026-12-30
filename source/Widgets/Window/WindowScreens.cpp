#include "Window.hpp"
#include <algorithm>

const RetroFuturaGUI::Screen* RetroFuturaGUI::Window::GetScreen() const
{
    const DockRect rect { getScreenRect() };
    return ScreenManager::GetScreenAt(rect._Position + rect._Size / 2);
}

RetroFuturaGUI::ScreenRectangle RetroFuturaGUI::Window::GetScreenRectangle() const
{
    const DockRect rect { getScreenRect() };
    const Screen* screen { GetScreen() };

    if(!screen)
        return ScreenRectangle { ._Position = rect._Position, ._Size = rect._Size };

    return ScreenRectangle { ._Position = rect._Position - screen->GetRectangle()._Position, ._Size = rect._Size };
}

void RetroFuturaGUI::Window::Connect_OnScreenChange(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onScreenChangeAsync.Connect(slot);
    else
        _onScreenChange.Connect(slot);
}

void RetroFuturaGUI::Window::Disconnect_OnScreenChange(const typename Signal<>::Slot& slot)
{
    _onScreenChange.Disconnect(slot);
    _onScreenChangeAsync.Disconnect(slot);
}

void RetroFuturaGUI::Window::followScreen()
{
    const Screen* screen { GetScreen() };

    if(!screen)
        return;

    const bool isSame { _isScreenSeen && screen->GetName() == _screenName && screen->GetResolution() == _screenResolution && screen->GetOrientation() == _screenOrientation };

    if(isSame)
        return;

    const bool isFirst { !_isScreenSeen };
    _screenName = screen->GetName();
    _screenResolution = screen->GetResolution();
    _screenOrientation = screen->GetOrientation();
    _isScreenSeen = true;

    if(isFirst)
        return;

    _onScreenChange.Emit();
    _onScreenChangeAsync.EmitAsync();
}

void RetroFuturaGUI::Window::addCompanion(Window& companion)
{
    if(_companions.end() != std::ranges::find(_companions, &companion))
        return;

    _companions.push_back(&companion);
}

void RetroFuturaGUI::Window::removeCompanion(Window& companion)
{
    std::erase(_companions, &companion);
}

void RetroFuturaGUI::Window::interactCompanions()
{
    //By index, as a slot of a companion's widgets may add or take away another
    for(uSize index { 0 }; index < _companions.size(); ++index)
    {
        Window* companion { _companions[index] };

        if(!companion)
            continue;

        companion->Interact();
    }
}

void RetroFuturaGUI::Window::updateCompanions()
{
    for(uSize index { 0 }; index < _companions.size(); ++index)
    {
        Window* companion { _companions[index] };

        if(!companion)
            continue;

        companion->Update();
    }
}

void RetroFuturaGUI::Window::drawCompanions()
{
    for(uSize index { 0 }; index < _companions.size(); ++index)
    {
        Window* companion { _companions[index] };

        if(!companion)
            continue;

        companion->Draw();
    }
}

bool RetroFuturaGUI::Window::isLiveWindow(const Window* window)
{
    return getAllWindows().end() != std::ranges::find(getAllWindows(), window);
}