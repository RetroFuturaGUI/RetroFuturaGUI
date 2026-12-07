#include "Pulse.hpp"

void RetroFuturaGUI::Pulse::Show(const bool show)
{
    _isShown = show;
}

bool RetroFuturaGUI::Pulse::IsShown() const
{
    return _isShown;
}

void RetroFuturaGUI::Pulse::SetLevel(std::span<const f32> level)
{
    _level = level;
}

void RetroFuturaGUI::Pulse::SetAmount(const f32 amount)
{
    _amount = amount;
}

f32 RetroFuturaGUI::Pulse::GetAmount() const
{
    return _amount;
}

f32 RetroFuturaGUI::Pulse::getScale() const
{
    if(!_isShown || _level.empty())
        return 1.0f;

    f32 level { 0.0f };

    for(const f32 value : _level)
        level += value / static_cast<f32>(_level.size());

    return 1.0f + level * _amount;
}