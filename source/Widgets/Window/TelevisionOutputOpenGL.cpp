//A PC and Android choose no television signal, so nothing can be switched and every value stays false or 0
#include "TelevisionOutput.hpp"

bool RetroFuturaGUI::TelevisionOutput::CanUseProgressiveScan()
{
    return false;
}

bool RetroFuturaGUI::TelevisionOutput::CanUseWidescreen()
{
    return false;
}

bool RetroFuturaGUI::TelevisionOutput::CanUseRefreshRate(const u32)
{
    return false;
}

void RetroFuturaGUI::TelevisionOutput::Save()
{
}