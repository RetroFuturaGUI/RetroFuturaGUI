#pragma once
#include "IncludeHelper.hpp"
#include "EnvironmentView.hpp"
#include "ScreenManager.hpp"
#include "WidgetReference.hpp"
#include <glm/glm.hpp>
#include <memory>
#include <string>

namespace RetroFuturaGUI
{
    class Environment;
    class Scene;
    class Window;

    /// @brief A screen besides the main one that shows Fishtank VR's room. A borderless window filling it, with one view of the
    ///        room through the screen as it stands on the desk. The main window drives it, after its popups
    class FishtankScreen final
    {
    public:
        /// @brief Opens the window on the screen, for the host window, showing the world
        FishtankScreen(Window& host, const Screen& screen, Environment& world);
        FishtankScreen() = delete;
        FishtankScreen(const FishtankScreen&) = delete;
        FishtankScreen(FishtankScreen&&) = delete;
        auto operator =(const FishtankScreen&) = delete;
        auto operator =(FishtankScreen&&) = delete;

        /// @brief Closes the window, its view with it
        ~FishtankScreen();

        /// @brief Returns the system's name of the screen it fills
        const std::string& GetScreenName() const;

        /// @brief Fills the screen again where it lies now, when it moved or changed its size
        void Fill(const Screen& screen);

        /// @brief Sees the room through the screen's corners from the eye, all in the world's units
        void SetView(const glm::vec3& lowerLeft, const glm::vec3& lowerRight, const glm::vec3& upperLeft, const glm::vec3& eye);

    private:
        /// @brief Makes the window's scene: one cell, filled by the view of the world. With the window's context current
        void buildScene(Environment& world);

        /// @brief Takes the scene out of the window and frees it, its view with it. With the window's context current
        void closeScene();

        static constexpr i32 _driverFullscreenMargin { 1 }; //pixels the window reaches past its screen's bottom edge

        Window* _host { nullptr };
        std::unique_ptr<Window> _window { nullptr };
        std::unique_ptr<Scene> _scene { nullptr }; //destroyed before the window, with the window's context current
        WidgetReference<EnvironmentView> _view {};
        std::string _screenName {};
        ScreenRectangle _filled {}; //where the window was put last
    };
}