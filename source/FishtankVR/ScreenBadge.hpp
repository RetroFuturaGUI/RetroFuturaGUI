#pragma once
#include "IncludeHelper.hpp"
#include "ScreenManager.hpp"
#include "IntVector2.hpp"
#include <memory>
#include <string_view>

namespace RetroFuturaGUI
{
    class Scene;
    class Window;

    /// @brief A small window near a screen's lower left corner showing its number and name large, so the user knows which
    ///        screen is which. Fishtank VR's screen settings show one on every screen for Identify. The host window drives it
    class ScreenBadge final
    {
    public:
        /// @brief Opens the badge on the screen, for the host window
        ScreenBadge(Window& host, const Screen& screen, const uSize number);
        ScreenBadge() = delete;
        ScreenBadge(const ScreenBadge&) = delete;
        ScreenBadge(ScreenBadge&&) = delete;
        auto operator =(const ScreenBadge&) = delete;
        auto operator =(ScreenBadge&&) = delete;

        /// @brief Closes the window, its scene with it
        ~ScreenBadge();

    private:
        /// @brief Makes the window's scene. The number above the screen's name. With the window's context current
        void buildScene(const uSize number, std::string_view name);

        static constexpr IntVector2 _size { 320, 200 }; //pixels
        static constexpr i32 _edgeDistance { 48 }; //pixels from the screen's left and bottom edges

        Window* _host { nullptr };
        std::unique_ptr<Window> _window { nullptr };
        std::unique_ptr<Scene> _scene { nullptr }; //destroyed before the window, with the window's context current
    };
}