/* The GameCube's television output. libogc has a video mode for every mix of standard, refresh rate and scan. Those used here
   all draw 640 by 480 pixels, so a switch between them leaves the layout as it is
*/
#include "TelevisionOutput.hpp"

bool RetroFuturaGUI::TelevisionOutput::CanUseProgressiveScan()
{
    return 0 != VIDEO_HaveComponentCable();
}

bool RetroFuturaGUI::TelevisionOutput::CanUseWidescreen()
{
    return true; //the picture stays 640 pixels wide, so every console can
}

bool RetroFuturaGUI::TelevisionOutput::CanUseRefreshRate(const u32 refreshRate)
{
    return 60 == refreshRate || (50 == refreshRate && isPal());
}

void RetroFuturaGUI::TelevisionOutput::Save()
{
    SYS_SetProgressiveScan(_wanted._IsProgressiveScan ? 1 : 0);

    if(isPal())
        SYS_SetEuRGB60(60 == _wanted._RefreshRate ? 1 : 0);
}

GXRModeObj* RetroFuturaGUI::TelevisionOutput::start()
{
    //A PAL console always starts at 50 Hz itself whatever its settings say
    Settings saved
    {
        ._IsProgressiveScan = CanUseProgressiveScan() && 0 != SYS_GetProgressiveScan(),
        ._IsWidescreen = false,
        ._RefreshRate = isPal() && 0 == SYS_GetEuRGB60() ? 50u : 60u
    };
    const bool isPalAt60 { isPal() && 60 == saved._RefreshRate };

    //The television may be another one than the settings were made for.
    if((saved._IsProgressiveScan || isPalAt60) && isSafeStartAsked())
        saved = Settings { ._IsProgressiveScan = false, ._IsWidescreen = false, ._RefreshRate = isPal() ? 50u : 60u };

    _shown = saved;
    _wanted = saved;
    return chooseMode(_shown);
}

GXRModeObj* RetroFuturaGUI::TelevisionOutput::takeChange()
{
    GXRModeObj
        * shownMode { chooseMode(_shown) },
        * wantedMode { chooseMode(_wanted) };
    _shown = _wanted;
    return shownMode == wantedMode ? nullptr : wantedMode;
}

GXRModeObj* RetroFuturaGUI::TelevisionOutput::getLargestMode()
{
    return isPal() ? &TVPal576IntDfScale : chooseMode(_shown);
}

i32 RetroFuturaGUI::TelevisionOutput::getLayoutWidth(const i32 pictureWidth)
{
    return _shown._IsWidescreen ? pictureWidth * 4 / 3 : pictureWidth;
}

bool RetroFuturaGUI::TelevisionOutput::isPal()
{
    const u32 standard { VIDEO_GetCurrentTvMode() };
    return VI_PAL == standard || VI_EURGB60 == standard;
}

bool RetroFuturaGUI::TelevisionOutput::isSafeStartAsked()
{
    PAD_Init();

    for(uSize frame { 0 }; _padWaitFrames > frame; ++frame)
    {
        VIDEO_WaitVSync();
        PAD_ScanPads();

        for(i32 port { 0 }; PAD_CHANMAX > port; ++port)
        {
            if(0 != (PAD_ButtonsHeld(port) & PAD_BUTTON_B))
                return true;
        }
    }

    return false;
}

GXRModeObj* RetroFuturaGUI::TelevisionOutput::chooseMode(const Settings& settings)
{
    const bool isProgressiveScan { settings._IsProgressiveScan };

    if(isPal())
    {
        if(60 == settings._RefreshRate)
            return isProgressiveScan ? &TVEurgb60Hz480Prog : &TVEurgb60Hz480IntDf;

        return isProgressiveScan ? &TVPal576ProgScale : &TVPal576IntDfScale;
    }

    if(VI_MPAL == VIDEO_GetCurrentTvMode())
        return isProgressiveScan ? &TVMpal480Prog : &TVMpal480IntDf;

    return isProgressiveScan ? &TVNtsc480Prog : &TVNtsc480IntDf;
}