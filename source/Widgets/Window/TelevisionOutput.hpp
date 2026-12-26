/* How a console shows the app on its television: progressive scan, widescreen, and 50 or 60 pictures per second. The markup
   reads the same values in its conditions (<if ProgressiveScan is True>).

   A PC and Android have no such output. There every value stays false or 0, and the setters change nothing. A console to come
   (Wii, Dreamcast, PS2) needs only a file of its own for what differs, as TelevisionOutputLibogc.cpp is the GameCube's.
*/
#pragma once
#include "config.hpp"
#if defined(RFG_RENDERER_LIBOGC)
    #include <gccore.h>
#endif

namespace RetroFuturaGUI
{
    class TelevisionOutput final
    {
    public:
    //What the television shows now
        /// @brief Whether each picture is sent whole (480p, 576p) instead of as two halves in turn
        static bool IsProgressiveScan();

        /// @brief Whether the layout is made for a 16:9 television, which stretches the picture to its width
        static bool IsWidescreen();

        /// @brief How many pictures per second the television shows, 50 or 60. 0 on a platform without this output
        static u32 GetRefreshRate();

    //What it could show.
        /// @brief Whether the console can send progressive scan, which takes a component cable on the GameCube
        static bool CanUseProgressiveScan();
        static bool CanUseWidescreen();

        /// @brief Whether the console can show this many pictures per second. 50 is for PAL consoles only
        static bool CanUseRefreshRate(const u32 refreshRate);

    //Changes, which show once the frame is over.
        /// @brief Switches progressive scan. The picture goes black for a moment. Not every television can show it, so ask
        ///        whether to keep it, and go back when nobody answers
        /// @return false when the console can't, which changes nothing
        static bool SetProgressiveScan(const bool isProgressiveScan);

        /// @brief Lays the windows out for a 16:9 or a 4:3 television. The television has to be set to the same shape
        /// @return false when the console can't, which changes nothing
        static bool SetWidescreen(const bool isWidescreen);

        /// @brief Switches between 50 and 60 pictures per second. The picture goes black for a moment
        /// @return false when the console can't which changes nothing
        static bool SetRefreshRate(const u32 refreshRate);

        /// @brief Keeps progressive scan and the refresh rate in the console's own settings, for the next start and for other
        ///        programs. Holding B while the app starts leaves them out once. Widescreen has no place there
        static void Save();

    private:
        friend class Surface;

        struct Settings //without values of its own, as the ones below are set before the class is complete
        {
            bool
                _IsProgressiveScan,
                _IsWidescreen;
            u32 _RefreshRate;
        };

        static inline Settings
            _shown {},
            _wanted {}; //what the setters ask for, until the frame is over

#if defined(RFG_RENDERER_LIBOGC)
        static constexpr u32 _padWaitFrames { 10 }; //a controller answers a few pictures after it was asked first

        /// @brief Takes the console's settings over and returns the video mode they come to
        static GXRModeObj* start();

        /// @brief Takes what the setters asked for over
        /// @return The video mode to switch to or nullptr when it stays the same
        static GXRModeObj* takeChange();

        /// @brief The video mode with the most lines the console can be switched to, which its pictures need the memory for
        static GXRModeObj* getLargestMode();

        /// @brief How wide the layout is for a picture this many pixels wide. A widescreen television stretches it by a third
        static i32 getLayoutWidth(const i32 pictureWidth);

        static bool isPal();
        static bool isSafeStartAsked();
        static GXRModeObj* chooseMode(const Settings& settings);
#endif
    };
}