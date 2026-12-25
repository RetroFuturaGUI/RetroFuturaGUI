#include "DeskPlacement.hpp"
#include "Math.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <print>

RetroFuturaGUI::Vector2 RetroFuturaGUI::DeskPlacement::GetSize(const DeskLayout& desk, const Screen& screen, bool& isGuessed)
{
    isGuessed = false;
    const IntVector2 pixelSize { screen.GetRectangle()._Size };

    if(const std::optional<Vector2> size { desk.FindSize(screen.GetName(), pixelSize) })
        return *size;

    const Vector2 reported { screen.GetPhysicalSize() };

    if(0.0f < reported._X && 0.0f < reported._Y)
        return reported;

    isGuessed = true;
    return Vector2(pixelSize) * (25.4f / (_guessedDotsPerInch * screen.GetScalingFactor()));
}

std::vector<RetroFuturaGUI::PlacedScreen> RetroFuturaGUI::DeskPlacement::Place(const DeskLayout& desk, const Screen& mainScreen)
{
    const DeskLayout converted { Convert(desk, mainScreen) };
    std::vector<PlacedScreen> placed { placeOwnPlaces(converted, mainScreen) };
    placeAsTheSystem(converted, placed);
    return placed;
}

RetroFuturaGUI::DeskLayout RetroFuturaGUI::DeskPlacement::Convert(const DeskLayout& desk, const Screen& mainScreen)
{
    DeskLayout converted { desk };

    if(converted._SensorBarSide)
    {
        bool isGuessed { false };
        const Vector2 mainSize { GetSize(converted, mainScreen, isGuessed) };
        const f32 side { SensorBarSide::Top == *converted._SensorBarSide ? 1.0f : -1.0f };

        if(!converted._SensorBarPosition)
            converted._SensorBarPosition = Vector3(0.0f, (0.5f * mainSize._Y + _sensorBarGap) * side, 0.0f); //past the picture's edge, as older files had it

        converted._SensorBarSide.reset();
    }

    std::vector<std::string> waiting {};

    for(DeskScreen& screen : converted._Screens)
    {
        if(!screen._Attachment)
            continue;

        if(screen._Name == mainScreen.GetName())
        {
            screen._Attachment.reset(); //the main screen is the origin, standing against nothing
            continue;
        }

        if(ScreenManager::GetScreen(screen._Name))
            waiting.push_back(screen._Name);
    }

    if(waiting.empty())
        return converted;

    //The gaps between the pictures become the frames of the edges they share first, since a frame moves the box's middle
    //away from its picture. The pictures then stay where the older file stood them
    for(const std::string& name : waiting)
    {
        static constexpr i32
            parentEdges[] { 1, 0, 2, 3 }, //by DeskSide: the parent's right, left, top or bottom edge
            childEdges[] { 0, 1, 3, 2 }; //the child's edge against it

        DeskScreen& child { findOrAddScreen(converted, name) };

        if(!child._Attachment)
            continue;

        const DeskAttachment attachment { *child._Attachment };
        const std::string parentName { attachment._AttachedTo.empty() ? mainScreen.GetName() : attachment._AttachedTo };
        const uSize side { static_cast<uSize>(attachment._Side) % 4 };
        const Screen
            *childScreen { ScreenManager::GetScreen(name) },
            *parentScreen { ScreenManager::GetScreen(parentName) };

        if(!childScreen)
            continue;

        child._Frame[getLandscapeEdge(childEdges[side], getRotation(converted, *childScreen))] = attachment._SideGap;

        if(!parentScreen)
            continue;

        DeskScreen& parent { findOrAddScreen(converted, parentName) }; //may move the child, which isn't used past here

        if(parent._Position)
            continue; //standing on its own already, so its frame would move its picture

        parent._Frame[getLandscapeEdge(parentEdges[side], getRotation(converted, *parentScreen))] = attachment._Gap;
    }

    //Outward from the main screen: each round places those whose screen to stand against is placed already
    std::vector<PlacedScreen> placed { placeOwnPlaces(converted, mainScreen) };

    for(bool isPlacing { true }; isPlacing && !waiting.empty(); )
    {
        isPlacing = false;

        for(auto it = waiting.begin(); waiting.end() != it; )
        {
            const DeskScreen* waitingScreen { converted.FindScreen(*it) };

            if(!waitingScreen || !waitingScreen->_Attachment)
            {
                it = waiting.erase(it);
                continue;
            }

            const DeskAttachment attachment { *waitingScreen->_Attachment };
            const std::string parentName { attachment._AttachedTo.empty() ? mainScreen.GetName() : attachment._AttachedTo };
            const auto parent { std::ranges::find(placed, parentName, &PlacedScreen::_Name) };
            const Screen* connected { ScreenManager::GetScreen(*it) };

            if(placed.end() == parent || !connected)
            {
                ++it;
                continue;
            }

            bool isGuessed { false };
            const PlacedScreen against { placeAgainst(*parent, attachment, GetSize(converted, *connected, isGuessed)) };
            PlacedScreen screen { standUp(converted, *connected, against._Right, against._Up) };
            screen._LowerLeft = against._LowerLeft;

            DeskScreen& target { findOrAddScreen(converted, *it) };
            takePose(screen, target);
            target._Attachment.reset();
            placed.push_back(screen);
            it = waiting.erase(it);
            isPlacing = true;
        }
    }

    for(const std::string& name : waiting)
        std::println("ERROR::FISHTANKVR::SCREEN_NOT_PLACED::{}::its AttachedTo leads back to itself. Placed as the system's display layout puts it", name);

    return converted;
}

RetroFuturaGUI::DeskLayout RetroFuturaGUI::DeskPlacement::PinScreens(const DeskLayout& desk, const Screen& mainScreen)
{
    DeskLayout pinned { Convert(desk, mainScreen) };
    const std::vector<PlacedScreen> placed { Place(pinned, mainScreen) };

    for(const PlacedScreen& screen : placed)
    {
        DeskScreen& named { findOrAddScreen(pinned, screen._Name) };

        if(screen._Name == mainScreen.GetName())
        {
            named._ShowsRoom = true; //always does
            continue;
        }

        takePose(screen, named);
    }

    if(!placed.empty())
        pinned._SensorBarPosition = GetSensorBarCentre(pinned, placed.front());

    return pinned;
}

RetroFuturaGUI::DeskLayout RetroFuturaGUI::DeskPlacement::ArrangeAsTheSystem(const DeskLayout& desk, const Screen& mainScreen)
{
    DeskLayout arranged { Convert(desk, mainScreen) };

    for(DeskScreen& screen : arranged._Screens)
    {
        screen._Position.reset();
        screen._Angle = 0.0f;
        screen._Tilt = 0.0f;
    }

    return PinScreens(arranged, mainScreen);
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::DeskPlacement::GetSensorBarCentre(const DeskLayout& desk, const PlacedScreen& mainScreen)
{
    if(desk._SensorBarPosition)
        return *desk._SensorBarPosition;

    if(desk._SensorBarSide)
        return Vector3(0.0f, (0.5f * mainScreen._Size._Y + _sensorBarGap) * (SensorBarSide::Top == *desk._SensorBarSide ? 1.0f : -1.0f), 0.0f);

    const Vector3 boxBottom { mainScreen._LowerLeft + mainScreen._Right * (0.5f * mainScreen._Size._X) - mainScreen._Up * mainScreen._Frame._W };
    return boxBottom - Vector3(0.0f, _sensorBarGap, 0.0f);
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::DeskPlacement::TurnAroundUp(const Vector3& point, const f32 angle)
{
    const f32
        cosine { std::cos(angle) },
        sine { std::sin(angle) };
    return Vector3(point._X * cosine + point._Z * sine, point._Y, point._Z * cosine - point._X * sine);
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::DeskPlacement::TiltBack(const Vector3& point, const f32 angle)
{
    const f32
        cosine { std::cos(angle) },
        sine { std::sin(angle) };
    return Vector3(point._X, point._Y * cosine + point._Z * sine, point._Z * cosine - point._Y * sine);
}

std::vector<RetroFuturaGUI::PlacedScreen> RetroFuturaGUI::DeskPlacement::placeOwnPlaces(const DeskLayout& desk, const Screen& mainScreen)
{
    const DeskScreen* mainDesk { desk.FindScreen(mainScreen.GetName()) };
    PlacedScreen main { standUp(desk, mainScreen, 0.0f, mainDesk ? mainDesk->_Tilt : 0.0f) };
    main._LowerLeft = -main._Right * (0.5f * main._Size._X) - main._Up * (0.5f * main._Size._Y);
    main._ShowsRoom = true;
    std::vector<PlacedScreen> placed { main };

    for(const Screen& connected : ScreenManager::GetScreens())
    {
        if(connected.GetName() == mainScreen.GetName())
            continue;

        const DeskScreen* screen { desk.FindScreen(connected.GetName()) };

        if(!screen || !screen->_Position)
            continue; //where the system's display layout puts it

        PlacedScreen standing { standUp(desk, connected, screen->_Angle, screen->_Tilt) };
        standing.MoveBoxMiddleTo(*screen->_Position);
        placed.push_back(standing);
    }

    return placed;
}

RetroFuturaGUI::PlacedScreen RetroFuturaGUI::DeskPlacement::standUp(const DeskLayout& desk, const Screen& screen, const f32 angle, const f32 tilt)
{
    const f32
        turn { Math::DegreesToRadians(angle) },
        lean { Math::DegreesToRadians(tilt) };
    return standUp(desk, screen, TurnAroundUp(Vector3(1.0f, 0.0f, 0.0f), turn), TurnAroundUp(TiltBack(Vector3(0.0f, 1.0f, 0.0f), lean), turn));
}

RetroFuturaGUI::PlacedScreen RetroFuturaGUI::DeskPlacement::standUp(const DeskLayout& desk, const Screen& screen, const Vector3& right, const Vector3& up)
{
    const DeskScreen* named { desk.FindScreen(screen.GetName()) };
    const DeskScreen deskScreen { named ? *named : DeskScreen::Named(screen.GetName()) };
    bool isGuessed { false };

    return PlacedScreen
    {
        ._Name = screen.GetName(),
        ._LowerLeft = Vector3(0.0f),
        ._Right = right,
        ._Up = up,
        ._Size = GetSize(desk, screen, isGuessed),
        ._Frame = turnFrame(deskScreen._Frame, getRotation(desk, screen)),
        ._Depth = deskScreen._Depth,
        ._ShowsRoom = deskScreen._ShowsRoom
    };
}

void RetroFuturaGUI::DeskPlacement::placeAsTheSystem(const DeskLayout& desk, std::vector<PlacedScreen>& placed)
{
    std::vector<const Screen*> waiting {};

    for(const Screen& connected : ScreenManager::GetScreens())
    {
        if(placed.end() == std::ranges::find(placed, connected.GetName(), &PlacedScreen::_Name))
            waiting.push_back(&connected);
    }

    while(!waiting.empty())
    {
        auto nearest { waiting.end() };
        uSize neighbourIndex { 0 };
        const Screen* neighbourScreen { nullptr };
        i32 nearestGap { std::numeric_limits<i32>::max() };

        for(auto it = waiting.begin(); waiting.end() != it; ++it)
        {
            for(uSize index = 0; index < placed.size(); ++index)
            {
                const Screen* neighbour { ScreenManager::GetScreen(placed[index]._Name) };

                if(!neighbour)
                    continue;

                const i32 gap { getDesktopGap((*it)->GetRectangle(), neighbour->GetRectangle()) };

                if(nearestGap <= gap)
                    continue;

                nearest = it;
                neighbourIndex = index;
                neighbourScreen = neighbour;
                nearestGap = gap;
            }
        }

        if(!neighbourScreen)
            return; //no placed screen is connected to stand against

        const PlacedScreen neighbour { placed[neighbourIndex] }; //copied, as placing grows the list
        placed.push_back(placeBeside(desk, **nearest, neighbour, *neighbourScreen));
        waiting.erase(nearest);
    }
}

RetroFuturaGUI::PlacedScreen RetroFuturaGUI::DeskPlacement::placeBeside(const DeskLayout& desk, const Screen& screen, const PlacedScreen& neighbour, const Screen& neighbourScreen)
{
    const ScreenRectangle
        rectangle { screen.GetRectangle() },
        other { neighbourScreen.GetRectangle() };
    const IntVector2
        start { rectangle._Position },
        end { rectangle._Position + rectangle._Size },
        otherStart { other._Position },
        otherEnd { other._Position + other._Size };

    //Which side of the neighbour it lies on the desktop, whose y runs downward. Overlapping, by where its middle lies
    DeskSide side { DeskSide::Right };

    if(start._X >= otherEnd._X)
        side = DeskSide::Right;
    else if(end._X <= otherStart._X)
        side = DeskSide::Left;
    else if(end._Y <= otherStart._Y)
        side = DeskSide::Above;
    else if(start._Y >= otherEnd._Y)
        side = DeskSide::Below;
    else
    {
        const Vector2 apart { Vector2(start + end - otherStart - otherEnd) * 0.5f };
        side = std::abs(apart._X) >= std::abs(apart._Y) ? (0.0f < apart._X ? DeskSide::Right : DeskSide::Left) : (0.0f < apart._Y ? DeskSide::Below : DeskSide::Above);
    }

    PlacedScreen placed { standUp(desk, screen, neighbour._Right, neighbour._Up) };
    const Vector2 mmPerPixel { neighbour._Size / Vector2::Maximum(Vector2(other._Size), Vector2(1.0f)) };
    const Vector4
        &frame { placed._Frame },
        &neighbourFrame { neighbour._Frame };
    const f32
        top { neighbour._Size._Y - static_cast<f32>(start._Y - otherStart._Y) * mmPerPixel._Y }, //its picture's top edge, lined up as on the desktop
        left { static_cast<f32>(start._X - otherStart._X) * mmPerPixel._X };
    Vector2 corner { 0.0f }; //its picture's lower-left corner, along the neighbour's picture from that one's

    switch(side)
    {
        case DeskSide::Right:
            corner = Vector2(neighbour._Size._X + neighbourFrame._Y + frame._X, top - placed._Size._Y);
            break;

        case DeskSide::Left:
            corner = Vector2(-(neighbourFrame._X + frame._Y + placed._Size._X), top - placed._Size._Y);
            break;

        case DeskSide::Above:
            corner = Vector2(left, neighbour._Size._Y + neighbourFrame._Z + frame._W);
            break;

        case DeskSide::Below:
            corner = Vector2(left, -(neighbourFrame._W + frame._Z + placed._Size._Y));
            break;
    }

    placed._LowerLeft = neighbour._LowerLeft + neighbour._Right * corner._X + neighbour._Up * corner._Y;
    return placed;
}

i32 RetroFuturaGUI::DeskPlacement::getDesktopGap(const ScreenRectangle& first, const ScreenRectangle& second)
{
    const IntVector2 apart { IntVector2::Maximum(IntVector2::Maximum(first._Position - (second._Position + second._Size), second._Position - (first._Position + first._Size)), IntVector2(0)) };
    return apart._X + apart._Y;
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::DeskPlacement::turnFrame(const Vector4& frame, const ScreenOrientation rotation)
{
    Vector4 standing { 0.0f };

    for(i32 edge = 0; 4 > edge; ++edge)
        standing[edge] = frame[getLandscapeEdge(edge, rotation)];

    return standing;
}

i32 RetroFuturaGUI::DeskPlacement::getLandscapeEdge(const i32 standingEdge, const ScreenOrientation rotation)
{
    //Portrait is the box turned a quarter clockwise, seen from the front, as Windows' Portrait wants it. its Landscape left
    //edge is on top. PortraitFlipped is turned the other way, LandscapeFlipped upside down
    static constexpr i32 landscapeEdges[4][4]
    {
        { 0, 1, 2, 3 }, //Landscape
        { 3, 2, 0, 1 }, //Portrait
        { 1, 0, 3, 2 }, //LandscapeFlipped
        { 2, 3, 1, 0 } //PortraitFlipped
    };

    return landscapeEdges[static_cast<uSize>(rotation) % 4][static_cast<uSize>(standingEdge) % 4];
}

RetroFuturaGUI::ScreenOrientation RetroFuturaGUI::DeskPlacement::getRotation(const DeskLayout& desk, const Screen& screen)
{
    const DeskScreen* named { desk.FindScreen(screen.GetName()) };

    if(!named)
        return screen.GetOrientation();

    return named->_Rotation.value_or(screen.GetOrientation());
}

void RetroFuturaGUI::DeskPlacement::takePose(const PlacedScreen& placed, DeskScreen& screen)
{
    //The picture's right stays level as Angle and Tilt turn it. A roll can't be written, so it is dropped
    if(0.001f < std::abs(placed._Right._Y))
        std::println("WARNING::FISHTANKVR::SCREEN_ROLL_DROPPED::{}::its picture's bottom edge isn't level", placed._Name);

    const f32 angle { std::atan2(-placed._Right._Z, placed._Right._X) };
    const Vector3 untwisted { TurnAroundUp(placed._Up, -angle) };

    //Rounded to a thousandth of a degree and a hundredth of a mm, so the file reads 90 rather than 90.000002.
    screen._Angle = std::round(Math::RadiansToDegrees(angle) * 1000.0f) / 1000.0f;
    screen._Tilt = std::round(Math::RadiansToDegrees(std::atan2(-untwisted._Z, untwisted._Y)) * 1000.0f) / 1000.0f;
    screen._Position = (placed.GetBoxMiddle() * 100.0f).GetRounded() / 100.0f;
}

RetroFuturaGUI::DeskScreen& RetroFuturaGUI::DeskPlacement::findOrAddScreen(DeskLayout& desk, std::string_view name)
{
    const auto found { std::ranges::find(desk._Screens, name, &DeskScreen::_Name) };

    if(desk._Screens.end() != found)
        return *found;

    desk._Screens.push_back(DeskScreen::Named(name));
    return desk._Screens.back();
}

RetroFuturaGUI::PlacedScreen RetroFuturaGUI::DeskPlacement::placeAgainst(const PlacedScreen& parent, const DeskAttachment& attachment, const Vector2& size)
{
    const f32
        angle { Math::DegreesToRadians(attachment._Angle) },
        shift { getShift(parent, attachment, size) };
    const Vector3 facing { parent.GetFacing() };
    PlacedScreen placed
    {
        ._Name = {},
        ._LowerLeft = Vector3(0.0f),
        ._Right = parent._Right,
        ._Up = parent._Up,
        ._Size = size,
        ._Frame = Vector4(0.0f),
        ._Depth = 0.0f,
        ._ShowsRoom = false
    };

    //The edge they share lies Gap mm past the parent's picture. From there this screen's picture starts SideGap mm on, along
    //the way it runs: outward from the parent, turned toward the viewer by its angle
    switch(attachment._Side)
    {
        case DeskSide::Right:
        {
            const Vector3 away { parent._Right * std::cos(angle) + facing * std::sin(angle) };
            const Vector3 edge { parent._LowerLeft + parent._Right * (parent._Size._X + attachment._Gap) };
            placed._LowerLeft = edge + away * attachment._SideGap + parent._Up * shift;
            placed._Right = away;
            break;
        }

        case DeskSide::Left:
        {
            const Vector3 away { -parent._Right * std::cos(angle) + facing * std::sin(angle) };
            const Vector3 edge { parent._LowerLeft - parent._Right * attachment._Gap };
            const Vector3 lowerRight { edge + away * attachment._SideGap + parent._Up * shift };
            placed._LowerLeft = lowerRight + away * size._X;
            placed._Right = -away;
            break;
        }

        case DeskSide::Above:
        {
            const Vector3 away { parent._Up * std::cos(angle) + facing * std::sin(angle) };
            const Vector3 edge { parent._LowerLeft + parent._Up * (parent._Size._Y + attachment._Gap) };
            placed._LowerLeft = edge + away * attachment._SideGap + parent._Right * shift;
            placed._Up = away;
            break;
        }

        case DeskSide::Below:
        {
            const Vector3 away { -parent._Up * std::cos(angle) + facing * std::sin(angle) };
            const Vector3 edge { parent._LowerLeft - parent._Up * attachment._Gap };
            const Vector3 upperLeft { edge + away * attachment._SideGap + parent._Right * shift };
            placed._LowerLeft = upperLeft + away * size._Y;
            placed._Up = -away;
            break;
        }
    }

    return placed;
}

f32 RetroFuturaGUI::DeskPlacement::getShift(const PlacedScreen& parent, const DeskAttachment& attachment, const Vector2& size)
{
    const bool isBeside { DeskSide::Right == attachment._Side || DeskSide::Left == attachment._Side };
    const f32 room { isBeside ? parent._Size._Y - size._Y : parent._Size._X - size._X }; //how much longer the parent's edge is
    DeskAlign align { attachment._Align };

    //An Align that names an edge the side doesn't have, such as Top above a screen centers it
    const bool isAlongSide { isBeside ? DeskAlign::Bottom == align || DeskAlign::Top == align : DeskAlign::Left == align || DeskAlign::Right == align };

    if(!isAlongSide && DeskAlign::Center != align)
    {
        std::println("ERROR::FISHTANKVR::ALIGN_DOESNT_FIT_SIDE::attached to {}::centered instead", attachment._AttachedTo);
        align = DeskAlign::Center;
    }

    switch(align)
    {
        case DeskAlign::Bottom:
        case DeskAlign::Left:
            return attachment._Offset;

        case DeskAlign::Top:
        case DeskAlign::Right:
            return room + attachment._Offset;

        case DeskAlign::Center:
            break;
    }

    return 0.5f * room + attachment._Offset;
}