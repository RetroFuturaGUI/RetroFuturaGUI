#include "TelevisionOutput.hpp"

bool RetroFuturaGUI::TelevisionOutput::IsProgressiveScan()
{
    return _shown._IsProgressiveScan;
}

bool RetroFuturaGUI::TelevisionOutput::IsWidescreen()
{
    return _shown._IsWidescreen;
}

u32 RetroFuturaGUI::TelevisionOutput::GetRefreshRate()
{
    return _shown._RefreshRate;
}

bool RetroFuturaGUI::TelevisionOutput::SetProgressiveScan(const bool isProgressiveScan)
{
    if(isProgressiveScan && !CanUseProgressiveScan()) //switching it off works with the cable pulled too
        return false;

    _wanted._IsProgressiveScan = isProgressiveScan;
    return true;
}

bool RetroFuturaGUI::TelevisionOutput::SetWidescreen(const bool isWidescreen)
{
    if(!CanUseWidescreen())
        return false;

    _wanted._IsWidescreen = isWidescreen;
    return true;
}

bool RetroFuturaGUI::TelevisionOutput::SetRefreshRate(const u32 refreshRate)
{
    if(!CanUseRefreshRate(refreshRate))
        return false;

    _wanted._RefreshRate = refreshRate;
    return true;
}