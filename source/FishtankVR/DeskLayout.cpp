#include "DeskLayout.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <sstream>
#include <string>

RetroFuturaGUI::DeskScreen RetroFuturaGUI::DeskScreen::Named(std::string_view name)
{
    return DeskScreen
    {
        ._Name = std::string(name),
        ._Position = std::nullopt,
        ._Frame = Vector4(10.0f),
        ._Resolution = IntVector2(0),
        ._DiagonalSize = 0.0f,
        ._AspectRatio = 0.0f,
        ._Depth = 30.0f,
        ._Angle = 0.0f,
        ._Tilt = 0.0f,
        ._Rotation = std::nullopt,
        ._Orientation = std::nullopt,
        ._Attachment = std::nullopt,
        ._ShowsRoom = false
    };
}

RetroFuturaGUI::DeskLayout RetroFuturaGUI::DeskLayout::Read(std::string_view text)
{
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
            isInDesk = _deskHeader == line;
            screen = nullptr;

            if(!line.starts_with(_screenHeader) || !line.ends_with(']'))
                continue;

            desk._Screens.push_back(DeskScreen::Named(std::string_view(line).substr(_screenHeader.size(), line.size() - _screenHeader.size() - 1)));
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
            desk._SensorBarPosition = readVector<Vector3>(value);
        else if("SensorBarAngle" == key)
            desk._SensorBarAngle = readNumber(value).value_or(0.0f);
        else if("SensorBarTilt" == key)
            desk._SensorBarTilt = readNumber(value).value_or(0.0f);
        else if("EyeOffset" == key)
            desk._EyeOffset = readVector<Vector3>(value).value_or(desk._EyeOffset);
        else if("WiiRemote" == key)
            desk._WiiRemotePlayer = static_cast<u32>(std::clamp(readNumber(value).value_or(0.0f), 0.0f, static_cast<f32>(_wiiRemotePlayerCount)));
    }

    //An older file's Angle turned the screen around the edge it shares, not around the vertical
    for(DeskScreen& oldScreen : desk._Screens)
    {
        if(!oldScreen._Attachment)
            continue;

        oldScreen._Attachment->_Angle = oldScreen._Angle;
        oldScreen._Angle = 0.0f;
    }

    return desk;
}

std::string RetroFuturaGUI::DeskLayout::Write(std::string_view text, const DeskLayout& desk)
{
    std::string written;
    bool isInDesk { false };
    std::istringstream lines { std::string(text) };
    std::string line;

    while(std::getline(lines, line))
    {
        if(!line.empty() && '\r' == line.back())
            line.pop_back();

        if(!line.empty() && '[' == line.front())
            isInDesk = line.starts_with(_deskHeader); //the screens' headers start the same way

        if(isInDesk)
            continue;

        written += line;
        written += '\n';
    }

    while(written.ends_with("\n\n"))
        written.pop_back();

    const DeskLayout defaults {};

    if(!written.empty())
        written += '\n'; //a blank line before each section, as the window layout has

    written += _deskHeader;
    written += '\n';

    if(FishtankSource::WiiRemote != desk._Source)
        written += std::format("Source={}\n", FishtankSource::Mouse == desk._Source ? "Mouse" : "Simulated");

    if(desk._SensorBarSide)
        written += std::format("SensorBarSide={}\n", SensorBarSide::Top == *desk._SensorBarSide ? "Top" : "Bottom");

    if(defaults._SensorBarWidth != desk._SensorBarWidth)
        written += std::format("SensorBarWidth={}\n", desk._SensorBarWidth);

    if(desk._SensorBarPosition)
        written += std::format("SensorBarPosition={}\n", writeVector<Vector3>(*desk._SensorBarPosition));

    if(0.0f != desk._SensorBarAngle)
        written += std::format("SensorBarAngle={}\n", desk._SensorBarAngle);

    if(0.0f != desk._SensorBarTilt)
        written += std::format("SensorBarTilt={}\n", desk._SensorBarTilt);

    if(defaults._EyeOffset != desk._EyeOffset)
        written += std::format("EyeOffset={}\n", writeVector<Vector3>(desk._EyeOffset));

    if(0 != desk._WiiRemotePlayer)
        written += std::format("WiiRemote={}\n", desk._WiiRemotePlayer);

    for(const DeskScreen& screen : desk._Screens)
        written += '\n' + writeScreen(screen);

    return written;
}

std::optional<RetroFuturaGUI::Vector2> RetroFuturaGUI::DeskLayout::FindSize(std::string_view name, const IntVector2& pixelSize) const
{
    const DeskScreen* screen { FindScreen(name) };

    if(!screen || 0.0f >= screen->_DiagonalSize)
        return std::nullopt;

    const f32
        longerPixels { static_cast<f32>(std::max(pixelSize._X, pixelSize._Y)) },
        shorterPixels { static_cast<f32>(std::max(std::min(pixelSize._X, pixelSize._Y), 1)) };

    //The longer side's share of the diagonal, whichever way the monitor stands.
    f32 aspectRatio { 0.0f < screen->_AspectRatio ? screen->_AspectRatio : longerPixels / shorterPixels };
    aspectRatio = std::max(aspectRatio, 1.0f / aspectRatio);
    const f32
        longerMm { screen->_DiagonalSize * 25.4f * aspectRatio / std::sqrt(1.0f + aspectRatio * aspectRatio) },
        shorterMm { longerMm / aspectRatio };

    return pixelSize._X >= pixelSize._Y ? Vector2(longerMm, shorterMm) : Vector2(shorterMm, longerMm);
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
    else if("Position" == key)
        screen._Position = readVector<Vector3>(value);
    else if("Frame" == key)
        screen._Frame = Vector4::Maximum(readVector<Vector4>(value).value_or(screen._Frame), Vector4(0.0f));
    else if("Depth" == key)
        screen._Depth = std::max(readNumber(value).value_or(screen._Depth), 0.0f);
    else if("Angle" == key)
        screen._Angle = readNumber(value).value_or(0.0f);
    else if("Tilt" == key)
        screen._Tilt = readNumber(value).value_or(0.0f);
    else if("Rotation" == key)
        screen._Rotation = readOrientation(value);
    else if("Orientation" == key)
        screen._Orientation = readOrientation(value);
    else if("Resolution" == key)
        screen._Resolution = IntVector2(readVector<Vector2>(value).value_or(Vector2(0.0f)));
    else if("AttachedTo" == key)
        attachmentOf(screen)._AttachedTo = value;
    else if("Offset" == key)
        attachmentOf(screen)._Offset = readNumber(value).value_or(0.0f);
    else if("Gap" == key)
        attachmentOf(screen)._Gap = std::max(readNumber(value).value_or(0.0f), 0.0f);
    else if("SideGap" == key)
        attachmentOf(screen)._SideGap = std::max(readNumber(value).value_or(0.0f), 0.0f);
    else if("Side" == key)
    {
        DeskAttachment& attachment { attachmentOf(screen) };

        if("Right" == value)
            attachment._Side = DeskSide::Right;
        else if("Left" == value)
            attachment._Side = DeskSide::Left;
        else if("Above" == value)
            attachment._Side = DeskSide::Above;
        else if("Below" == value)
            attachment._Side = DeskSide::Below;
    }
    else if("Align" == key)
    {
        DeskAttachment& attachment { attachmentOf(screen) };

        if("Center" == value)
            attachment._Align = DeskAlign::Center;
        else if("Bottom" == value)
            attachment._Align = DeskAlign::Bottom;
        else if("Top" == value)
            attachment._Align = DeskAlign::Top;
        else if("Left" == value)
            attachment._Align = DeskAlign::Left;
        else if("Right" == value)
            attachment._Align = DeskAlign::Right;
    }
}

RetroFuturaGUI::DeskAttachment& RetroFuturaGUI::DeskLayout::attachmentOf(DeskScreen& screen)
{
    if(!screen._Attachment)
        screen._Attachment = DeskAttachment {};

    return *screen._Attachment;
}

std::string RetroFuturaGUI::DeskLayout::writeScreen(const DeskScreen& screen)
{
    static constexpr std::string_view
        sideNames[] { "Right", "Left", "Above", "Below" },
        alignNames[] { "Center", "Bottom", "Top", "Left", "Right" };

    const DeskScreen defaults { DeskScreen::Named(screen._Name) };
    std::string written { std::format("{}{}]\n", _screenHeader, screen._Name) };

    if(screen._ShowsRoom)
        written += "ShowsRoom=1\n";

    if(IntVector2(0) != screen._Resolution)
        written += std::format("Resolution={},{}\n", screen._Resolution._X, screen._Resolution._Y);

    if(screen._Orientation)
        written += std::format("Orientation={}\n", getOrientationName(*screen._Orientation));

    if(screen._Rotation)
        written += std::format("Rotation={}\n", getOrientationName(*screen._Rotation));

    if(0.0f < screen._DiagonalSize)
        written += std::format("DiagonalSize={}\n", screen._DiagonalSize);

    if(0.0f < screen._AspectRatio)
        written += std::format("AspectRatio={}\n", screen._AspectRatio);

    if(defaults._Frame != screen._Frame)
        written += std::format("Frame={}\n", writeVector<Vector4>(screen._Frame));

    if(defaults._Depth != screen._Depth)
        written += std::format("Depth={}\n", screen._Depth);

    if(screen._Position)
        written += std::format("Position={}\n", writeVector<Vector3>(*screen._Position));

    //An older file's screen that couldn't be given a place of its own yet keeps its old keys, Angle in their sense
    if(screen._Attachment)
    {
        const DeskAttachment& attachment { *screen._Attachment };

        if(!attachment._AttachedTo.empty())
            written += std::format("AttachedTo={}\n", attachment._AttachedTo);

        written += std::format("Side={}\nAlign={}\n", sideNames[static_cast<uSize>(attachment._Side)], alignNames[static_cast<uSize>(attachment._Align)]);

        if(0.0f != attachment._Offset)
            written += std::format("Offset={}\n", attachment._Offset);

        if(0.0f != attachment._Angle)
            written += std::format("Angle={}\n", attachment._Angle);

        if(0.0f != attachment._Gap)
            written += std::format("Gap={}\n", attachment._Gap);

        if(0.0f != attachment._SideGap)
            written += std::format("SideGap={}\n", attachment._SideGap);
    }
    else if(0.0f != screen._Angle)
        written += std::format("Angle={}\n", screen._Angle);

    if(0.0f != screen._Tilt)
        written += std::format("Tilt={}\n", screen._Tilt);

    return written;
}

std::optional<RetroFuturaGUI::ScreenOrientation> RetroFuturaGUI::DeskLayout::readOrientation(std::string_view value)
{
    if("Landscape" == value)
        return ScreenOrientation::Landscape;

    if("Portrait" == value)
        return ScreenOrientation::Portrait;

    if("LandscapeFlipped" == value)
        return ScreenOrientation::LandscapeFlipped;

    if("PortraitFlipped" == value)
        return ScreenOrientation::PortraitFlipped;

    return std::nullopt;
}

std::string_view RetroFuturaGUI::DeskLayout::getOrientationName(const ScreenOrientation orientation)
{
    switch(orientation)
    {
        case ScreenOrientation::Portrait:
            return "Portrait";

        case ScreenOrientation::LandscapeFlipped:
            return "LandscapeFlipped";

        case ScreenOrientation::PortraitFlipped:
            return "PortraitFlipped";

        case ScreenOrientation::Landscape:
            break;
    }

    return "Landscape";
}

template<typename VectorType>
std::optional<VectorType> RetroFuturaGUI::DeskLayout::readVector(std::string_view value)
{
    constexpr uSize axisCount { std::extent_v<decltype(VectorType::_Data)> };
    VectorType vector {};

    for(uSize axis { 0 }; axisCount > axis; ++axis)
    {
        const uSize comma { value.find(',') };
        const std::optional<f32> number { readNumber(value.substr(0, comma)) };

        if(!number)
            return std::nullopt;

        vector[axis] = *number;

        if(std::string_view::npos == comma)
            return axisCount - 1 == axis ? std::optional<VectorType>(vector) : std::nullopt;

        value.remove_prefix(comma + 1);
    }

    return std::nullopt; //more numbers than axes
}

template<typename VectorType>
std::string RetroFuturaGUI::DeskLayout::writeVector(const VectorType& vector)
{
    constexpr uSize axisCount { std::extent_v<decltype(VectorType::_Data)> };
    std::string written { std::format("{}", vector[0]) };

    for(uSize axis { 1 }; axisCount > axis; ++axis)
        written += std::format(",{}", vector[axis]);

    return written;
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