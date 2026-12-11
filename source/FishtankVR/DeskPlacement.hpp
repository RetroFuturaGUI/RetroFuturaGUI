#pragma once
#include "IncludeHelper.hpp"
#include "DeskLayout.hpp"
#include "ScreenManager.hpp"
#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief A screen's picture as it stands on the desk, in mm from the middle of the main screen's picture: x right, y up, z toward the viewer
    struct PlacedScreen
    {
        std::string _Name {};
        glm::vec3
            _LowerLeft { 0.0f },
            _Right { 1.0f, 0.0f, 0.0f }, //along its width.
            _Up { 0.0f, 1.0f, 0.0f }; //along its height.
        glm::vec2 _Size { 0.0f }; //mm across and down.

        glm::vec3 GetLowerRight() const { return _LowerLeft + _Right * _Size.x; }
        glm::vec3 GetUpperLeft() const { return _LowerLeft + _Up * _Size.y; }

        /// @brief The way it faces, toward the viewer.
        glm::vec3 GetFacing() const { return glm::normalize(glm::cross(_Right, _Up)); }
    };

    /// @brief Stands the screens of the desk where they are: the main screen flat around the origin, each further one against
    ///        the screen it is attached to, turned toward the viewer around the edge they share, with the gaps between them
    class DeskPlacement final
    {
    public:
        DeskPlacement() = delete;

        /// @brief Returns the screen's picture size in mm, across and down: the user's, else the monitor's own report, else guessed
        ///        at 96 dpi by its scaling, which isGuessed tells
        static glm::vec2 GetSize(const DeskLayout& desk, const Screen& screen, bool& isGuessed);

        /// @brief Places the main screen and every connected screen set to show the room that is attached, through others or
        ///        directly, to it. Attached to nothing named, a screen stands against the main one. One that can't be reached
        ///        is left out and reported
        static std::vector<PlacedScreen> Place(const DeskLayout& desk, const Screen& mainScreen);

    private:
        /// @brief Stands the screen against its parent, turned around their shared edge
        static PlacedScreen placeAgainst(const PlacedScreen& parent, const DeskScreen& screen, const glm::vec2& size);

        /// @brief How far the screen is moved along the shared edge from where the parent starts, by its Align and Offset
        static f32 getShift(const PlacedScreen& parent, const DeskScreen& screen, const glm::vec2& size);

        static constexpr f32 _guessedDotsPerInch { 96.0f }; //of a screen without a size, at a scaling factor of 1
    };
}