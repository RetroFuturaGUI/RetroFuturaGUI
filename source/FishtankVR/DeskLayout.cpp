#include "DeskLayout.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <sstream>
#include <string>

RetroFuturaGUI::DeskLayout RetroFuturaGUI::DeskLayout::Read(std::string_view text)
{
    constexpr std::string_view
        deskHeader { "[FishtankVR]" },
        screenHeader { "[FishtankVR][" };

    DeskLayout desk {};
    DeskScreen* screen { nullptr };
    bool isInDesk { false };
    std::istringstream lines { std::string(text) };
    std::string line;

    while(std::getline(lines, line))
    {
        if(!line.empty() && '\r' == line.back())
            line.pop_back();

        if(line.empty() || ';' == line.front())
            continue;

        //Any other section, such as a window's, ends the desk's
        if('[' == line.front())
        {
            isInDesk = deskHeader == line;
            screen = nullptr;

            if(!line.starts_with(screenHeader) || !line.ends_with(']'))
                continue;

            desk._Screens.push_back(DeskScreen
            {
                ._Name = line.substr(screenHeader.size(), line.size() - screenHeader.size() - 1),
                ._AttachedTo = {},
                ._DiagonalSize = 0.0f,
                ._AspectRatio = 0.0f,
                ._Offset = 0.0f,
                ._Angle = 0.0f,
                ._Gap = 0.0f,
                ._SideGap = 0.0f,
                ._Side = DeskSide::Right,
                ._Align = DeskAlign::Center,
                ._ShowsRoom = false
            });
            screen = &desk._Screens.back();
            continue;
        }

        const uSize equals { line.find('=') };

        if(std::string::npos == equals)
            continue;

        const std::string_view
            key { std::string_view(line).substr(0, equals) },
            value { std::string_view(line).substr(equals + 1) };

        if(screen)
        {
            readScreenLine(*screen, key, value);
            continue;
        }

        if(!isInDesk)
            continue;

        if("Source" == key)
        {
            if("WiiRemote" == value)
                desk._Source = FishtankSource::WiiRemote;
            else if("Mouse" == value)
                desk._Source = FishtankSource::Mouse;
            else if("Simulated" == value)
                desk._Source = FishtankSource::Simulated;
        }
        else if("SensorBarSide" == key)
            desk._SensorBarSide = "Top" == value ? SensorBarSide::Top : SensorBarSide::Bottom;
        else if("SensorBarWidth" == key)
            desk._SensorBarWidth = std::max(readNumber(value).value_or(desk._SensorBarWidth), 1.0f);
        else if("SensorBarPosition" == key)
            desk._SensorBarPosition = readVector(value);
        else if("SensorBarAngle" == key)
            desk._SensorBarAngle = readNumber(value).value_or(0.0f);
        else if("EyeOffset" == key)
            desk._EyeOffset = readVector(value).value_or(desk._EyeOffset);
    }

    return desk;
}

std::optional<glm::vec2> RetroFuturaGUI::DeskLayout::FindSize(std::string_view name, const glm::ivec2& pixelSize) const
{
    const DeskScreen* screen { FindScreen(name) };

    if(!screen || 0.0f >= screen->_DiagonalSize)
        return std::nullopt;

    const f32
        longerPixels { static_cast<f32>(std::max(pixelSize.x, pixelSize.y)) },
        shorterPixels { static_cast<f32>(std::max(std::min(pixelSize.x, pixelSize.y), 1)) };

    //The longer side's share of the diagonal, whichever way the monitor stands.
    f32 aspectRatio { 0.0f < screen->_AspectRatio ? screen->_AspectRatio : longerPixels / shorterPixels };
    aspectRatio = std::max(aspectRatio, 1.0f / aspectRatio);
    const f32
        longerMm { screen->_DiagonalSize * 25.4f * aspectRatio / std::sqrt(1.0f + aspectRatio * aspectRatio) },
        shorterMm { longerMm / aspectRatio };

    return pixelSize.x >= pixelSize.y ? glm::vec2(longerMm, shorterMm) : glm::vec2(shorterMm, longerMm);
}

const RetroFuturaGUI::DeskScreen* RetroFuturaGUI::DeskLayout::FindScreen(std::string_view name) const
{
    const auto found { std::ranges::find(_Screens, name, &DeskScreen::_Name) };
    return _Screens.end() == found ? nullptr : &*found;
}

void RetroFuturaGUI::DeskLayout::readScreenLine(DeskScreen& screen, std::string_view key, std::string_view value)
{
    if("DiagonalSize" == key)
        screen._DiagonalSize = std::max(readNumber(value).value_or(0.0f), 0.0f);
    else if("AspectRatio" == key)
        screen._AspectRatio = std::max(readNumber(value).value_or(0.0f), 0.0f);
    else if("ShowsRoom" == key)
        screen._ShowsRoom = "1" == value || "True" == value;
    else if("AttachedTo" == key)
        screen._AttachedTo = value;
    else if("Offset" == key)
        screen._Offset = readNumber(value).value_or(0.0f);
    else if("Angle" == key)
        screen._Angle = readNumber(value).value_or(0.0f);
    else if("Gap" == key)
        screen._Gap = std::max(readNumber(value).value_or(0.0f), 0.0f);
    else if("SideGap" == key)
        screen._SideGap = std::max(readNumber(value).value_or(0.0f), 0.0f);
    else if("Side" == key)
    {
        if("Right" == value)
            screen._Side = DeskSide::Right;
        else if("Left" == value)
            screen._Side = DeskSide::Left;
        else if("Above" == value)
            screen._Side = DeskSide::Above;
        else if("Below" == value)
            screen._Side = DeskSide::Below;
    }
    else if("Align" == key)
    {
        if("Center" == value)
            screen._Align = DeskAlign::Center;
        else if("Bottom" == value)
            screen._Align = DeskAlign::Bottom;
        else if("Top" == value)
            screen._Align = DeskAlign::Top;
        else if("Left" == value)
            screen._Align = DeskAlign::Left;
        else if("Right" == value)
            screen._Align = DeskAlign::Right;
    }
}

std::optional<glm::vec3> RetroFuturaGUI::DeskLayout::readVector(std::string_view value)
{
    glm::vec3 vector { 0.0f };

    for(i32 axis = 0; 3 > axis; ++axis)
    {
        const uSize comma { value.find(',') };
        const std::optional<f32> number { readNumber(value.substr(0, comma)) };

        if(!number)
            return std::nullopt;

        vector[axis] = *number;

        if(std::string_view::npos == comma)
            return 2 == axis ? std::optional<glm::vec3>(vector) : std::nullopt;

        value.remove_prefix(comma + 1);
    }

    return std::nullopt; //more than three numbers.
}

std::optional<f32> RetroFuturaGUI::DeskLayout::readNumber(std::string_view value)
{
    while(!value.empty() && ' ' == value.front())
        value.remove_prefix(1);

    f32 number { 0.0f };
    const auto [end, error] { std::from_chars(value.data(), value.data() + value.size(), number) };

    if(std::errc {} != error)
        return std::nullopt;

    return number;
}