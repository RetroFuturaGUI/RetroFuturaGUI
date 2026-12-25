#pragma once
#include "IncludeHelper.hpp"
#include "Monitors.hpp"
#include "IntVector2.hpp"
#include "Vector2.hpp"
#include <string>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief How a screen's picture is turned, as the system's display settings turn it. Flipped is upside down
    RFG_EXPORT enum class ScreenOrientation : u32
    {
        Landscape,
        Portrait,
        LandscapeFlipped,
        PortraitFlipped
    };

    /// @brief A rectangle on the desktop or on a screen, in pixels: its top-left corner, y running downward, and its size
    RFG_EXPORT struct ScreenRectangle
    {
        IntVector2
            _Position { 0 },
            _Size { 0 };
    };

    /// @brief One connected screen, as the system shows it now. It holds nothing about where it stands on the desk
    RFG_EXPORT class Screen final
    {
    public:
        explicit Screen(const PlatformBridge::MonitorInfo& monitor);

        /// @brief Returns the system's name for it, such as \\.\DISPLAY2 or DP-2
        const std::string& GetName() const;

        /// @brief Returns where it lies on the desktop (pixels)
        const ScreenRectangle& GetRectangle() const;

        /// @brief Returns the part of it windows are placed in, without taskbars and panels
        const ScreenRectangle& GetWorkArea() const;

        /// @brief Returns the pixels across and down, as the system shows them now
        IntVector2 GetResolution() const;

        ScreenOrientation GetOrientation() const;
        f32 GetScalingFactor() const;

        /// @brief Returns how often it shows a new picture in Hz. 0 when unknown
        f32 GetRefreshRate() const;

        bool IsPrimary() const;

        /// @brief Returns its picture's size in mm, across and down as it is turned now as the monitor reports it. 0 when unknown
        Vector2 GetPhysicalSize() const;

        /// @brief Returns whether the desktop point lies on it
        bool Contains(const IntVector2& desktopPoint) const;

    private:
        std::string _name {};
        ScreenRectangle
            _rectangle {},
            _workArea {};
        Vector2 _physicalSize { 0.0f };
        f32
            _scalingFactor { 1.0f },
            _refreshRate { 0.0f };
        ScreenOrientation _orientation { ScreenOrientation::Landscape };
        bool _isPrimary { false };
    };

    /// @brief The connected screens. Read the first time they are asked for, and again by Refresh
    RFG_EXPORT class ScreenManager final
    {
    public:
        ScreenManager() = delete;

        /// @brief Reads the screens anew. Call it after one was connected, taken away or rearranged
        static void Refresh();

        static const std::vector<Screen>& GetScreens();

        /// @brief Returns the screen with the system's name, or nullptr when none is connected under it
        static const Screen* GetScreen(std::string_view name);

        /// @brief Returns the screen the desktop point lies on, or nullptr when it lies on none
        static const Screen* GetScreenAt(const IntVector2& desktopPoint);

    private:
        static inline std::vector<Screen> _screens {};
        static inline bool _isRead { false };
    };
}