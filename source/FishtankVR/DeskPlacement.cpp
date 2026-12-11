#include "DeskPlacement.hpp"
#include <algorithm>
#include <cmath>
#include <print>

glm::vec2 RetroFuturaGUI::DeskPlacement::GetSize(const DeskLayout& desk, const Screen& screen, bool& isGuessed)
{
    isGuessed = false;
    const glm::ivec2 pixelSize { screen.GetRectangle()._Size };

    if(const std::optional<glm::vec2> size { desk.FindSize(screen.GetName(), pixelSize) })
        return *size;

    const glm::vec2 reported { screen.GetPhysicalSize() };

    if(0.0f < reported.x && 0.0f < reported.y)
        return reported;

    isGuessed = true;
    return glm::vec2(pixelSize) * (25.4f / (_guessedDotsPerInch * screen.GetScalingFactor()));
}

std::vector<RetroFuturaGUI::PlacedScreen> RetroFuturaGUI::DeskPlacement::Place(const DeskLayout& desk, const Screen& mainScreen)
{
    bool isGuessed { false };
    const glm::vec2 mainSize { GetSize(desk, mainScreen, isGuessed) };
    std::vector<PlacedScreen> placed
    {
        PlacedScreen
        {
            ._Name = mainScreen.GetName(),
            ._LowerLeft = glm::vec3(-0.5f * mainSize, 0.0f),
            ._Right = glm::vec3(1.0f, 0.0f, 0.0f),
            ._Up = glm::vec3(0.0f, 1.0f, 0.0f),
            ._Size = mainSize
        }
    };

    std::vector<const DeskScreen*> waiting {};

    for(const DeskScreen& screen : desk._Screens)
    {
        if(!screen._ShowsRoom || screen._Name == mainScreen.GetName())
            continue;

        if(!ScreenManager::GetScreen(screen._Name))
            continue; //not connected now.

        waiting.push_back(&screen);
    }

    //Outward from the main screen: each round places those whose screen to attach to is placed already
    for(bool isPlacing { true }; isPlacing && !waiting.empty(); )
    {
        isPlacing = false;

        for(auto it = waiting.begin(); waiting.end() != it; )
        {
            const DeskScreen& screen { **it };
            const std::string& parentName { screen._AttachedTo.empty() ? mainScreen.GetName() : screen._AttachedTo };
            const auto parent { std::ranges::find(placed, parentName, &PlacedScreen::_Name) };
            const Screen* connected { ScreenManager::GetScreen(screen._Name) };

            if(placed.end() == parent || !connected)
            {
                ++it;
                continue;
            }

            const PlacedScreen parentScreen { *parent }; //copied, as placing may grow the list
            placed.push_back(placeAgainst(parentScreen, screen, GetSize(desk, *connected, isGuessed)));
            it = waiting.erase(it);
            isPlacing = true;
        }
    }

    for(const DeskScreen* screen : waiting)
        std::println("ERROR::FISHTANKVR::SCREEN_NOT_PLACED::{}::attached to {}, which shows no room or leads back to itself", screen->_Name, screen->_AttachedTo);

    return placed;
}

RetroFuturaGUI::PlacedScreen RetroFuturaGUI::DeskPlacement::placeAgainst(const PlacedScreen& parent, const DeskScreen& screen, const glm::vec2& size)
{
    const f32
        angle { glm::radians(screen._Angle) },
        shift { getShift(parent, screen, size) };
    const glm::vec3 facing { parent.GetFacing() };
    PlacedScreen placed { ._Name = screen._Name, ._LowerLeft = glm::vec3(0.0f), ._Right = parent._Right, ._Up = parent._Up, ._Size = size };

    //The edge they share lies Gap mm past the parent's picture. From there this screen's picture starts SideGap mm on, along
    //the way it runs: outward from the parent, turned toward the viewer by its angle
    switch(screen._Side)
    {
        case DeskSide::Right:
        {
            const glm::vec3 away { parent._Right * std::cos(angle) + facing * std::sin(angle) };
            const glm::vec3 edge { parent._LowerLeft + parent._Right * (parent._Size.x + screen._Gap) };
            placed._LowerLeft = edge + away * screen._SideGap + parent._Up * shift;
            placed._Right = away;
            break;
        }

        case DeskSide::Left:
        {
            const glm::vec3 away { -parent._Right * std::cos(angle) + facing * std::sin(angle) };
            const glm::vec3 edge { parent._LowerLeft - parent._Right * screen._Gap };
            const glm::vec3 lowerRight { edge + away * screen._SideGap + parent._Up * shift };
            placed._LowerLeft = lowerRight + away * size.x;
            placed._Right = -away;
            break;
        }

        case DeskSide::Above:
        {
            const glm::vec3 away { parent._Up * std::cos(angle) + facing * std::sin(angle) };
            const glm::vec3 edge { parent._LowerLeft + parent._Up * (parent._Size.y + screen._Gap) };
            placed._LowerLeft = edge + away * screen._SideGap + parent._Right * shift;
            placed._Up = away;
            break;
        }

        case DeskSide::Below:
        {
            const glm::vec3 away { -parent._Up * std::cos(angle) + facing * std::sin(angle) };
            const glm::vec3 edge { parent._LowerLeft - parent._Up * screen._Gap };
            const glm::vec3 upperLeft { edge + away * screen._SideGap + parent._Right * shift };
            placed._LowerLeft = upperLeft + away * size.y;
            placed._Up = -away;
            break;
        }
    }

    return placed;
}

f32 RetroFuturaGUI::DeskPlacement::getShift(const PlacedScreen& parent, const DeskScreen& screen, const glm::vec2& size)
{
    const bool isBeside { DeskSide::Right == screen._Side || DeskSide::Left == screen._Side };
    const f32 room { isBeside ? parent._Size.y - size.y : parent._Size.x - size.x }; //how much longer the parent's edge is
    DeskAlign align { screen._Align };

    //An Align that names an edge the side doesn't have, such as Top above a screen centers it
    const bool isAlongSide { isBeside ? DeskAlign::Bottom == align || DeskAlign::Top == align : DeskAlign::Left == align || DeskAlign::Right == align };

    if(!isAlongSide && DeskAlign::Center != align)
    {
        std::println("ERROR::FISHTANKVR::ALIGN_DOESNT_FIT_SIDE::{}::centered instead", screen._Name);
        align = DeskAlign::Center;
    }

    switch(align)
    {
        case DeskAlign::Bottom:
        case DeskAlign::Left:
            return screen._Offset;

        case DeskAlign::Top:
        case DeskAlign::Right:
            return room + screen._Offset;

        case DeskAlign::Center:
            break;
    }

    return 0.5f * room + screen._Offset;
}