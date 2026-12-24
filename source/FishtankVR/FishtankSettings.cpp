#define GLM_ENABLE_EXPERIMENTAL
#include "FishtankSettings.hpp"
#include "Button.hpp"
#include "CheckBox.hpp"
#include "ComboBox.hpp"
#include "Environment.hpp"
#include "EnvironmentView.hpp"
#include "FishtankVR.hpp"
#include "Label.hpp"
#include "Lasagna.hpp"
#include "MenuBar.hpp"
#include "Model.hpp"
#include "PlatformBridge.hpp"
#include "Scene.hpp"
#include "TextBox.hpp"
#include "Window.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/euler_angles.hpp>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <limits>

RetroFuturaGUI::FishtankSettings::FishtankSettings(FishtankVR& fishtankVR, const DeskLayout& desk, const Screen& mainScreen)
    : Popup<DeskLayout>("FishtankSettings", static_cast<i32>(_width), static_cast<i32>(_barHeight + static_cast<f32>(_panelRowCount) * _rowHeight + _buttonRowHeight)),
      _fishtankVR(&fishtankVR), _desk(DeskPlacement::PinScreens(desk, mainScreen)), _placed(DeskPlacement::Place(_desk, mainScreen)), _mainName(mainScreen.GetName())
{
    addMissingEntries();
    _shownDesk = DeskLayout::Write("", _desk);
    build(_mainName);
    resetView();
    showTrackerFields();
    selectScreen(0);
    _fishtankVR->showDesk(&_desk); //the real screens show what the popup does from now on

    if(_ok)
        _ok->Connect_OnClick([this]() { Close(_desk); }, false);

    if(_cancel)
        _cancel->Connect_OnClick([this]() { Dismiss(); }, false);

    if(_close)
        _close->Connect_OnClick([this]() { Dismiss(); }, false);

    if(_resetView)
        _resetView->Connect_OnClick([this]() { resetView(); }, false);

    if(_identify)
        _identify->Connect_OnClick([this]() { identify(); }, false);

    if(_arrange)
        _arrange->Connect_OnClick([this]() { arrangeAsTheSystem(); }, false);

    if(_screenChoice)
        _screenChoice->Connect_OnIndexChanged([this]() { selectScreen(_screenChoice->GetSelectedIndex()); }, false);

    if(!_host)
        return;

    if(Scene* scene { _host->GetScene() })
        scene->Connect_OnInteract([this]() { followFields(); }, false);

    AddScene(std::move(_host));
}

void RetroFuturaGUI::FishtankSettings::build(const std::string& mainName)
{
    Window* window { GetWindow() };

    if(!window)
        return;

    styleWindow(*window, "Fishtank VR screens");

    //The bar, a row per field and the buttons, down the panel. The preview spans the field rows on the left
    std::vector<f32> rowHeights { _barHeight };
    rowHeights.insert(rowHeights.end(), _panelRowCount, _rowHeight);
    rowHeights.push_back(_buttonRowHeight);
    f32 height { 0.0f };

    for(const f32 rowHeight : rowHeights)
        height += rowHeight;

    std::vector<f32> rowShares {};

    for(const f32 rowHeight : rowHeights)
        rowShares.push_back(rowHeight / height);

    //The preview's columns hold the buttons under it, the panel's the labels and four values
    const uSize valueColumnCount { _columnCount - _firstValueColumn };
    const f32 valueWidth { (_width - _previewWidth - _labelWidth) / static_cast<f32>(valueColumnCount) };
    std::vector<f32> columnShares(_previewColumnCount, _previewWidth / static_cast<f32>(_previewColumnCount) / _width);
    columnShares.push_back(_labelWidth / _width);
    columnShares.insert(columnShares.end(), valueColumnCount, valueWidth / _width);

    const AxisDefinition axis { ._RowDefinition = rowShares, ._ColumnDefinition = columnShares, ._LayerDefinition = { 1.0f } };
    const glm::vec2 windowSize { _width, height };
    _host = std::make_unique<ViewHost>("FishtankSettingsScene", window, axis);
    Lasagna* lasagna { _host->GetLasagna() };

    if(!lasagna)
        return;

    const ViewFont font { popupFont(PlatformBridge::Fonts::Weight::Normal) };
    MenuBar* bar { attachBar(*_host, *lasagna, "Fishtank VR screens", _columnCount, _barHeight, windowSize, font) };
    _close = bar ? bar->GetWidget<Button>(_barCloseIndex) : nullptr;

    //The main screen first, the others as the system lists them
    _pieces.push_back(ScreenPiece { ._Name = mainName, ._Box = nullptr, ._Picture = nullptr });

    for(const Screen& connected : ScreenManager::GetScreens())
    {
        if(connected.GetName() == mainName)
            continue;

        _pieces.push_back(ScreenPiece { ._Name = connected.GetName(), ._Box = nullptr, ._Picture = nullptr });
    }

    attachPreview(*lasagna);
    attachPanel(*lasagna, axis, windowSize);

    const ViewCell
        identifyCell { ._Row = _buttonRow, ._Column = 0, ._ColumnSpan = 1, ._SizingMode = SizingMode::FIXED, ._Layer = 0 },
        arrangeCell { ._Row = _buttonRow, ._Column = 1, ._ColumnSpan = 2, ._SizingMode = SizingMode::FIXED, ._Layer = 0 },
        resetCell { ._Row = _buttonRow, ._Column = 3, ._ColumnSpan = 1, ._SizingMode = SizingMode::FIXED, ._Layer = 0 },
        okCell { ._Row = _buttonRow, ._Column = _firstValueColumn, ._ColumnSpan = 2, ._SizingMode = SizingMode::FIXED, ._Layer = 0 },
        cancelCell { ._Row = _buttonRow, ._Column = _firstValueColumn + 2, ._ColumnSpan = 2, ._SizingMode = SizingMode::FIXED, ._Layer = 0 };
    _identify = _host->Attach<Button>("Identify", *lasagna, identifyCell);
    _arrange = _host->Attach<Button>("Arrange", *lasagna, arrangeCell);
    _resetView = _host->Attach<Button>("ResetView", *lasagna, resetCell);
    _ok = _host->Attach<Button>("Ok", *lasagna, okCell);
    _cancel = _host->Attach<Button>("Cancel", *lasagna, cancelCell);

    if(_identify)
        styleButton(*_identify, "Identify", cellSize(axis, windowSize, identifyCell), font);

    if(_arrange)
        styleButton(*_arrange, "Arrange as the system", cellSize(axis, windowSize, arrangeCell), font);

    if(_resetView)
        styleButton(*_resetView, "Reset view", cellSize(axis, windowSize, resetCell), font);

    if(_ok)
        styleButton(*_ok, "OK", cellSize(axis, windowSize, okCell), font);

    if(_cancel)
        styleButton(*_cancel, "Cancel", cellSize(axis, windowSize, cancelCell), font);
}

void RetroFuturaGUI::FishtankSettings::attachPanel(Lasagna& lasagna, const AxisDefinition& axis, const glm::vec2& windowSize)
{
    ViewFont font { popupFont(PlatformBridge::Fonts::Weight::Normal) };
    font._Size = FontManager::ToPixels(13.0f, FontSizeUnit::Points); //the rows are many, so the panel's text is smaller than the bar's

    const ViewCell
        screenCell { ._Row = 1, ._Column = _firstValueColumn, ._ColumnSpan = 4, ._SizingMode = SizingMode::FIXED, ._Layer = 0 },
        infoCell { ._Row = 2, ._Column = _labelColumn, ._ColumnSpan = 5, ._SizingMode = SizingMode::FIXED, ._Layer = 0 },
        showsRoomCell { ._Row = 3, ._Column = _firstValueColumn, ._ColumnSpan = 1, ._SizingMode = SizingMode::FIXED, ._Layer = 0 },
        rotationCell { ._Row = 4, ._Column = _firstValueColumn, ._ColumnSpan = 4, ._SizingMode = SizingMode::FIXED, ._Layer = 0 },
        trackerCell { ._Row = 12, ._Column = _labelColumn, ._ColumnSpan = 5, ._SizingMode = SizingMode::FIXED, ._Layer = 0 },
        sourceCell { ._Row = 13, ._Column = _firstValueColumn, ._ColumnSpan = 4, ._SizingMode = SizingMode::FIXED, ._Layer = 0 };

    attachLabel(lasagna, 1, "Screen", axis, windowSize);
    _screenChoice = _host->Attach<ComboBox>("Screen", lasagna, screenCell);

    //Numbered as Identify shows them
    if(_screenChoice)
    {
        styleComboBox(*_screenChoice, cellSize(axis, windowSize, screenCell), font);

        for(uSize index = 0; index < _pieces.size(); ++index)
            _screenChoice->AddItem(std::format("{}  {}{}", index + 1, _pieces[index]._Name, _pieces[index]._Name == _mainName ? " (main)" : ""));
    }

    _screenInfo = _host->Attach<Label>("ScreenInfo", lasagna, infoCell);

    if(_screenInfo)
        styleLabel(*_screenInfo, "", cellSize(axis, windowSize, infoCell), font);

    attachLabel(lasagna, 3, "Shows the room", axis, windowSize);
    _showsRoom = _host->Attach<CheckBox>("ShowsRoom", lasagna, showsRoomCell);

    if(_showsRoom)
    {
        const glm::vec3 checkSize { cellSize(axis, windowSize, showsRoomCell) };
        styleCheckBox(*_showsRoom, std::min(checkSize.x, checkSize.y));
    }

    attachLabel(lasagna, 4, "Rotation", axis, windowSize);
    _rotationChoice = _host->Attach<ComboBox>("Rotation", lasagna, rotationCell);

    if(_rotationChoice)
    {
        styleComboBox(*_rotationChoice, cellSize(axis, windowSize, rotationCell), font);

        for(const ScreenOrientation orientation : { ScreenOrientation::Landscape, ScreenOrientation::Portrait, ScreenOrientation::LandscapeFlipped, ScreenOrientation::PortraitFlipped })
            _rotationChoice->AddItem(getOrientationText(orientation));
    }

    attachLabel(lasagna, 5, "Diagonal (in)", axis, windowSize);
    attachNumber(lasagna, NumberField::DiagonalSize, 5, 0, 2, axis, windowSize);
    attachLabel(lasagna, 6, "Aspect ratio", axis, windowSize);
    attachNumber(lasagna, NumberField::AspectRatio, 6, 0, 2, axis, windowSize);
    attachLabel(lasagna, 7, "Frame (mm)", axis, windowSize);
    attachNumber(lasagna, NumberField::FrameLeft, 7, 0, 1, axis, windowSize);
    attachNumber(lasagna, NumberField::FrameRight, 7, 1, 1, axis, windowSize);
    attachNumber(lasagna, NumberField::FrameTop, 7, 2, 1, axis, windowSize);
    attachNumber(lasagna, NumberField::FrameBottom, 7, 3, 1, axis, windowSize);
    attachLabel(lasagna, 8, "Depth (mm)", axis, windowSize);
    attachNumber(lasagna, NumberField::Depth, 8, 0, 2, axis, windowSize);
    attachLabel(lasagna, 9, "Position (mm)", axis, windowSize);
    attachNumber(lasagna, NumberField::PositionX, 9, 0, 1, axis, windowSize);
    attachNumber(lasagna, NumberField::PositionY, 9, 1, 1, axis, windowSize);
    attachNumber(lasagna, NumberField::PositionZ, 9, 2, 1, axis, windowSize);
    attachLabel(lasagna, 10, "Angle (°)", axis, windowSize);
    attachNumber(lasagna, NumberField::Angle, 10, 0, 2, axis, windowSize);
    attachLabel(lasagna, 11, "Tilt (°)", axis, windowSize);
    attachNumber(lasagna, NumberField::Tilt, 11, 0, 2, axis, windowSize);

    if(Label* tracker { _host->Attach<Label>("Tracker", lasagna, trackerCell) })
        styleLabel(*tracker, "Tracker", cellSize(axis, windowSize, trackerCell), popupFont(PlatformBridge::Fonts::Weight::Bold));

    attachLabel(lasagna, 13, "Source", axis, windowSize);
    _sourceChoice = _host->Attach<ComboBox>("Source", lasagna, sourceCell);

    if(_sourceChoice)
    {
        styleComboBox(*_sourceChoice, cellSize(axis, windowSize, sourceCell), font);

        for(const std::string_view source : { "Wii Remote", "Mouse", "Simulated" })
            _sourceChoice->AddItem(source);
    }

    attachLabel(lasagna, 14, "Bar width (mm)", axis, windowSize);
    attachNumber(lasagna, NumberField::SensorBarWidth, 14, 0, 2, axis, windowSize);
    attachLabel(lasagna, 15, "Bar position", axis, windowSize);
    attachNumber(lasagna, NumberField::SensorBarX, 15, 0, 1, axis, windowSize);
    attachNumber(lasagna, NumberField::SensorBarY, 15, 1, 1, axis, windowSize);
    attachNumber(lasagna, NumberField::SensorBarZ, 15, 2, 1, axis, windowSize);
    attachLabel(lasagna, 16, "Bar angle (°)", axis, windowSize);
    attachNumber(lasagna, NumberField::SensorBarAngle, 16, 0, 2, axis, windowSize);
    attachLabel(lasagna, 17, "Bar tilt (°)", axis, windowSize);
    attachNumber(lasagna, NumberField::SensorBarTilt, 17, 0, 2, axis, windowSize);
    attachLabel(lasagna, 18, "Eye offset", axis, windowSize);
    attachNumber(lasagna, NumberField::EyeOffsetX, 18, 0, 1, axis, windowSize);
    attachNumber(lasagna, NumberField::EyeOffsetY, 18, 1, 1, axis, windowSize);
    attachNumber(lasagna, NumberField::EyeOffsetZ, 18, 2, 1, axis, windowSize);

    //The Wii Remote by the number on its LEDs
    const ViewCell wiiRemoteCell { ._Row = 19, ._Column = _firstValueColumn, ._ColumnSpan = 4, ._SizingMode = SizingMode::FIXED, ._Layer = 0 };
    attachLabel(lasagna, 19, "Wii Remote", axis, windowSize);
    _wiiRemoteChoice = _host->Attach<ComboBox>("WiiRemote", lasagna, wiiRemoteCell);

    if(_wiiRemoteChoice)
    {
        styleComboBox(*_wiiRemoteChoice, cellSize(axis, windowSize, wiiRemoteCell), font);
        _wiiRemoteChoice->SetDropDownPosition(IDropDown::DropDownPosition::Top);
        _wiiRemoteChoice->AddItem("First connected");

        for(u32 player = 1; player <= DeskLayout::_wiiRemotePlayerCount; ++player)
            _wiiRemoteChoice->AddItem(std::format("Player {}", player));
    }

    //What its camera sees, two rows tall, the eye read from it and the count of dots beside it
    attachLabel(lasagna, 20, "Camera", axis, windowSize);
    _cameraView = lasagna.AddWidget<Environment>("Camera", CellPlacement { ._Row = 20, ._Column = static_cast<u32>(_firstValueColumn), ._Layer = 0, ._SizingMode = SizingMode::FILL, ._RowSpan = 2, ._ColSpan = 2, ._LayerSpan = 1, ._Padding = _margin });

    if(_cameraView)
    {
        _cameraView->SetExtent(glm::vec3(1.0f, _cameraViewHeight, 0.1f));
        _cameraView->SetFit(EnvironmentFit::Contain);
        _cameraView->SetOrthographic();
        _cameraView->ShowDebugBox(true); //the camera's frame
        const std::string boxPath { toUtf8(PlatformBridge::Paths::GetModuleFolder() / "Resources" / "Models" / "Box" / "Box.obj") };

        for(uSize index = 0; index < _dots.size(); ++index)
        {
            _dots[index] = _cameraView->AddWidget<Model>(std::format("Dot{}", index), EnvironmentPlacement {});

            if(!_dots[index])
                continue;

            _dots[index]->LoadModel(boxPath);
            _dots[index]->SetDrawMask(ModelDrawMask::Color);
            _dots[index]->SetColor(_dotColors[index]);
            _cameraView->ShowWidget(_dots[index]->GetName(), false);
        }
    }

    const ViewCell
        eyeCell { ._Row = 20, ._Column = _firstValueColumn + 2, ._ColumnSpan = 2, ._SizingMode = SizingMode::FIXED, ._Layer = 0 },
        dotsCell { ._Row = 21, ._Column = _firstValueColumn + 2, ._ColumnSpan = 2, ._SizingMode = SizingMode::FIXED, ._Layer = 0 };
    _eyeReadout = _host->Attach<Label>("EyeReadout", lasagna, eyeCell);
    _cameraReadout = _host->Attach<Label>("CameraReadout", lasagna, dotsCell);

    if(_eyeReadout)
        styleLabel(*_eyeReadout, "", cellSize(axis, windowSize, eyeCell), font);

    if(_cameraReadout)
        styleLabel(*_cameraReadout, "", cellSize(axis, windowSize, dotsCell), font);
}

void RetroFuturaGUI::FishtankSettings::attachLabel(Lasagna& lasagna, const uSize row, std::string_view text, const AxisDefinition& axis, const glm::vec2& windowSize)
{
    ViewFont font { popupFont(PlatformBridge::Fonts::Weight::Normal) };
    font._Size = FontManager::ToPixels(13.0f, FontSizeUnit::Points);
    const ViewCell cell { ._Row = row, ._Column = _labelColumn, ._ColumnSpan = 1, ._SizingMode = SizingMode::FIXED, ._Layer = 0 };

    if(Label* label { _host->Attach<Label>(std::format("Label{}", row), lasagna, cell) })
        styleLabel(*label, text, cellSize(axis, windowSize, cell), font);
}

void RetroFuturaGUI::FishtankSettings::attachNumber(Lasagna& lasagna, const NumberField field, const uSize row, const uSize column, const uSize count, const AxisDefinition& axis, const glm::vec2& windowSize)
{
    static constexpr std::array<std::string_view, static_cast<uSize>(NumberField::Count)> placeholders
    {
        "from the monitor", "from the monitor", "left", "right", "top", "bottom", "", "x", "y", "z", "", "", "", "x", "y", "z", "", "", "x", "y", "z"
    };

    ViewFont font { popupFont(PlatformBridge::Fonts::Weight::Normal) };
    font._Size = FontManager::ToPixels(13.0f, FontSizeUnit::Points);
    const uSize index { static_cast<uSize>(field) };
    const ViewCell cell { ._Row = row, ._Column = _firstValueColumn + column, ._ColumnSpan = count, ._SizingMode = SizingMode::FIXED, ._Layer = 0 };
    TextBox* textBox { _host->Attach<TextBox>(std::format("Field{}", index), lasagna, cell) };

    if(!textBox)
        return;

    styleTextBox(*textBox, placeholders[index], cellSize(axis, windowSize, cell), font);
    _fields[index] = textBox;
}

void RetroFuturaGUI::FishtankSettings::attachPreview(Lasagna& lasagna)
{
    _preview = lasagna.AddWidget<Environment>("Preview", CellPlacement { ._Row = 1, ._Column = 0, ._Layer = 0, ._SizingMode = SizingMode::FILL, ._RowSpan = static_cast<u32>(_panelRowCount), ._ColSpan = static_cast<u32>(_previewColumnCount), ._LayerSpan = 1, ._Padding = _margin });

    if(!_preview)
        return;

    _preview->SetFit(EnvironmentFit::Contain);
    _preview->EnableClipping(true);
    _preview->SetPerspective(1000.0f); //set from the view each frame

    const std::string boxPath { toUtf8(PlatformBridge::Paths::GetModuleFolder() / "Resources" / "Models" / "Box" / "Box.obj") };
    Environment* world { _fishtankVR->findWorld() };

    //A dark box with lighter edges, the selected one's in the accent
    const auto attachBox = [this, &boxPath](std::string_view name, const glm::vec4& color) -> Model*
    {
        Model* box { _preview->AddWidget<Model>(name, EnvironmentPlacement {}) };

        if(!box)
            return nullptr;

        box->LoadModel(boxPath);
        box->SetDrawMask(ModelDrawMask::Color | ModelDrawMask::Wireframe);
        box->SetColor(color);
        box->GetWireframe().SetWidth(1.2f);
        return box;
    };

    for(uSize index = 0; index < _pieces.size(); ++index)
    {
        ScreenPiece& piece { _pieces[index] };
        piece._Box = attachBox(std::format("Box{}", index), _boxColor);
        piece._Picture = _preview->AddWidget<EnvironmentView>(std::format("Picture{}", index), EnvironmentPlacement {});

        piece._Number = _preview->AddWidget<Label>(std::format("Number{}", index), EnvironmentPlacement {});

        //A press selects the box, and tells a drag that it began on it
        if(piece._Box)
            piece._Box->Connect_OnClick([this, index]()
                {
                    _clickedScreen = index;
                    selectScreen(index);
                }, false);

        if(piece._Picture)
            piece._Picture->SetWorld(world);

        if(!piece._Number)
            continue;

        //Large on the picture, shown only while Identify shows the screens' numbers
        ViewFont numberFont { popupFont(PlatformBridge::Fonts::Weight::Bold) };
        numberFont._Size = FontManager::ToPixels(40.0f, FontSizeUnit::Points);
        styleLabel(*piece._Number, std::format("{}", index + 1), glm::vec3(1.0f), numberFont);
        piece._Number->GetText().SetBuiltInAlignment(styleKey(), TextAlignment::Center);
        _preview->ShowWidget(piece._Number->GetName(), false);
    }

    _sensorBar = attachBox("SensorBar", _sensorBarColor);
    _leftLed = attachBox("LeftLed", _ledColor);
    _rightLed = attachBox("RightLed", _ledColor);
    _eyeMarker = attachBox("Eye", _eyeColor); //where the tracker puts the eye, while it shows one

    if(_eyeMarker)
        _preview->ShowWidget(_eyeMarker->GetName(), false);

    if(!_sensorBar)
        return;

    _sensorBar->Connect_OnClick([this]()
        {
            _isSensorBarClicked = true;
            _isSensorBarSelected = true;
            _isPreviewChanged = true;
        }, false);
}

void RetroFuturaGUI::FishtankSettings::selectScreen(const uSize index)
{
    if(_pieces.size() <= index)
        return;

    _selected = index;
    _isSensorBarSelected = false;
    _isPreviewChanged = true;

    if(_screenChoice)
        _screenChoice->SetIndex(index, false);

    showScreenFields();
}

void RetroFuturaGUI::FishtankSettings::showScreenFields()
{
    const DeskScreen* screen { findSelectedScreen() };

    if(!screen)
        return;

    const Screen* connected { ScreenManager::GetScreen(screen->_Name) };

    if(!connected)
        return;

    const bool isMain { isMainSelected() };
    const glm::ivec2 resolution { connected->GetResolution() };
    const glm::vec2 reported { connected->GetPhysicalSize() };
    const std::string reportedSize { 0.0f < reported.x && 0.0f < reported.y ? std::format("reports {:.0f} x {:.0f} mm", reported.x, reported.y) : std::string("reports no size") };

    if(_screenInfo)
        _screenInfo->GetText().SetString(std::format("{} x {} px, {}, {}", resolution.x, resolution.y, getOrientationText(connected->GetOrientation()), reportedSize), false);

    //The main screen always shows the room, stands at the origin and faces the viewer
    if(_showsRoom)
    {
        _showsRoom->SetValue(isMain || screen->_ShowsRoom, false);
        _showsRoom->SetEnabled(!isMain, false);
    }

    if(_rotationChoice)
        _rotationChoice->SetIndex(static_cast<uSize>(screen->_Rotation.value_or(connected->GetOrientation())), false);

    if(0.0f < screen->_DiagonalSize)
        showNumber(NumberField::DiagonalSize, screen->_DiagonalSize);
    else if(TextBox* diagonal { _fields[static_cast<uSize>(NumberField::DiagonalSize)] })
        diagonal->GetText().SetString("", false);

    if(0.0f < screen->_AspectRatio)
        showNumber(NumberField::AspectRatio, screen->_AspectRatio);
    else if(TextBox* aspectRatio { _fields[static_cast<uSize>(NumberField::AspectRatio)] })
        aspectRatio->GetText().SetString("", false);

    showNumber(NumberField::FrameLeft, screen->_Frame.x);
    showNumber(NumberField::FrameRight, screen->_Frame.y);
    showNumber(NumberField::FrameTop, screen->_Frame.z);
    showNumber(NumberField::FrameBottom, screen->_Frame.w);
    showNumber(NumberField::Depth, screen->_Depth);
    showNumber(NumberField::Tilt, screen->_Tilt);

    const glm::vec3 position { screen->_Position.value_or(glm::vec3(0.0f)) };
    showNumber(NumberField::PositionX, position.x);
    showNumber(NumberField::PositionY, position.y);
    showNumber(NumberField::PositionZ, position.z);
    showNumber(NumberField::Angle, screen->_Angle);

    for(const NumberField field : { NumberField::PositionX, NumberField::PositionY, NumberField::PositionZ, NumberField::Angle })
    {
        TextBox* textBox { _fields[static_cast<uSize>(field)] };

        if(!textBox)
            continue;

        textBox->SetEnabled(!isMain, false);

        if(isMain)
            textBox->GetText().SetString("", false);
    }
}

void RetroFuturaGUI::FishtankSettings::showTrackerFields()
{
    if(_sourceChoice)
        _sourceChoice->SetIndex(static_cast<uSize>(_desk._Source), false);

    if(_wiiRemoteChoice)
        _wiiRemoteChoice->SetIndex(_desk._WiiRemotePlayer, false);

    const glm::vec3 barPosition { _desk._SensorBarPosition.value_or(glm::vec3(0.0f)) };
    showNumber(NumberField::SensorBarWidth, _desk._SensorBarWidth);
    showNumber(NumberField::SensorBarX, barPosition.x);
    showNumber(NumberField::SensorBarY, barPosition.y);
    showNumber(NumberField::SensorBarZ, barPosition.z);
    showNumber(NumberField::SensorBarAngle, _desk._SensorBarAngle);
    showNumber(NumberField::SensorBarTilt, _desk._SensorBarTilt);
    showNumber(NumberField::EyeOffsetX, _desk._EyeOffset.x);
    showNumber(NumberField::EyeOffsetY, _desk._EyeOffset.y);
    showNumber(NumberField::EyeOffsetZ, _desk._EyeOffset.z);
}

void RetroFuturaGUI::FishtankSettings::followFields()
{
    static constexpr uSize fieldCount { static_cast<uSize>(NumberField::Count) };
    std::array<std::optional<f32>, fieldCount> values {};
    bool isEveryValid { true };

    //A field the selected screen doesn't have, such as the main screen's position, is switched off and skipped
    for(uSize index = 0; index < fieldCount; ++index)
    {
        TextBox* textBox { _fields[index] };

        if(!textBox || !textBox->IsEnabled())
            continue;

        values[index] = readNumber(static_cast<NumberField>(index));
        textBox->SetInvalid(!values[index]);
        isEveryValid = isEveryValid && values[index].has_value();
    }

    if(_ok)
        _ok->SetEnabled(isEveryValid, false);

    //Every valid field goes into the desk, the invalid ones keep what it had
    DeskLayout edited { _desk };
    const auto take = [&values](const NumberField field, f32& target)
    {
        const std::optional<f32>& value { values[static_cast<uSize>(field)] };

        if(value)
            target = *value;
    };

    const auto screen { std::ranges::find(edited._Screens, _pieces.size() > _selected ? _pieces[_selected]._Name : std::string(), &DeskScreen::_Name) };
    const Screen* connected { edited._Screens.end() == screen ? nullptr : ScreenManager::GetScreen(screen->_Name) };

    if(connected)
    {
        const bool isMain { isMainSelected() };
        take(NumberField::DiagonalSize, screen->_DiagonalSize);
        take(NumberField::AspectRatio, screen->_AspectRatio);
        take(NumberField::FrameLeft, screen->_Frame.x);
        take(NumberField::FrameRight, screen->_Frame.y);
        take(NumberField::FrameTop, screen->_Frame.z);
        take(NumberField::FrameBottom, screen->_Frame.w);
        take(NumberField::Depth, screen->_Depth);
        take(NumberField::Tilt, screen->_Tilt);

        if(!isMain)
        {
            glm::vec3 position { screen->_Position.value_or(glm::vec3(0.0f)) };
            take(NumberField::PositionX, position.x);
            take(NumberField::PositionY, position.y);
            take(NumberField::PositionZ, position.z);
            screen->_Position = position;
            take(NumberField::Angle, screen->_Angle);
        }

        if(_showsRoom)
            screen->_ShowsRoom = isMain || _showsRoom->GetValue();

        //Written only where it differs from how the system turns the picture!
        if(_rotationChoice)
        {
            const ScreenOrientation rotation { static_cast<ScreenOrientation>(std::min<uSize>(_rotationChoice->GetSelectedIndex(), 3)) };
            screen->_Rotation = connected->GetOrientation() == rotation ? std::nullopt : std::optional<ScreenOrientation>(rotation);
        }
    }

    if(_sourceChoice)
        edited._Source = static_cast<FishtankSource>(std::min<uSize>(_sourceChoice->GetSelectedIndex(), 2));

    if(_wiiRemoteChoice)
        edited._WiiRemotePlayer = static_cast<u32>(std::min<uSize>(_wiiRemoteChoice->GetSelectedIndex(), DeskLayout::_wiiRemotePlayerCount));

    glm::vec3 barPosition { edited._SensorBarPosition.value_or(glm::vec3(0.0f)) };
    take(NumberField::SensorBarWidth, edited._SensorBarWidth);
    take(NumberField::SensorBarX, barPosition.x);
    take(NumberField::SensorBarY, barPosition.y);
    take(NumberField::SensorBarZ, barPosition.z);
    edited._SensorBarPosition = barPosition;
    take(NumberField::SensorBarAngle, edited._SensorBarAngle);
    take(NumberField::SensorBarTilt, edited._SensorBarTilt);
    take(NumberField::EyeOffsetX, edited._EyeOffset.x);
    take(NumberField::EyeOffsetY, edited._EyeOffset.y);
    take(NumberField::EyeOffsetZ, edited._EyeOffset.z);

    //Written out, the desk tells whether anything changed, as DeskLayout has no comparison of its own
    if(DeskLayout::Write("", edited) != _shownDesk)
    {
        _desk = std::move(edited);
        placeDesk();
    }

    //Identify's numbers go after a few seconds
    if(!_badges.empty() && _identifySeconds <= std::chrono::duration<f32>(std::chrono::steady_clock::now() - _identifyStart).count())
    {
        _badges.clear();

        for(const ScreenPiece& piece : _pieces)
        {
            if(!piece._Number || !_preview)
                continue;

            _preview->ShowWidget(piece._Number->GetName(), false);
        }
    }

    followPointer();
    showPreview();
    showTracking();
}

void RetroFuturaGUI::FishtankSettings::showTracking()
{
    //The eye in mm from the main screen's middle, in the preview too
    const std::optional<glm::vec3>& eye { _fishtankVR->GetEye() };
    std::string eyeText { eye ? std::format("Eye {:.0f}, {:.0f}, {:.0f} mm", eye->x, eye->y, eye->z) : std::string("No eye") };

    if(_eyeMarker && _preview)
    {
        _preview->ShowWidget(_eyeMarker->GetName(), eye.has_value());

        if(eye)
            _preview->SetPlacement(_eyeMarker->GetName(), EnvironmentPlacement { ._Position = toPreview(*eye), ._Size = glm::vec3(0.5f * _eyeMarkerSide), ._Rotation = getRotation(getViewTurn()) });
    }

    //The text only changes with what it says, so it isn't laid out anew every frame
    if(_eyeReadout && eyeText != _shownEyeText)
    {
        _eyeReadout->GetText().SetString(eyeText, false);
        _shownEyeText = std::move(eyeText);
    }

    const PlatformBridge::Controller* controller { _fishtankVR->findTrackingController() };
    const PlatformBridge::WiiRemote* wiiRemote { controller ? PlatformBridge::Controllers::GetWiiRemote(controller->_Id) : nullptr };
    uSize dotCount { 0 };

    for(uSize index = 0; index < _dots.size(); ++index)
    {
        if(!_dots[index] || !_cameraView)
            continue;

        const bool isSeen { wiiRemote && wiiRemote->_InfraredDots[index]._IsSeen };
        _cameraView->ShowWidget(_dots[index]->GetName(), isSeen);

        if(!isSeen)
            continue;

        //The camera's view spans the panel from -1 to 1 across and from -0.75 to 0.75 up
        const PlatformBridge::WiiRemoteInfraredDot& dot { wiiRemote->_InfraredDots[index] };
        _cameraView->SetPlacement(_dots[index]->GetName(), EnvironmentPlacement
        {
            ._Position = glm::vec3(dot._X * 2.0f - 1.0f, (dot._Y * 2.0f - 1.0f) * _cameraViewHeight, 0.0f),
            ._Size = glm::vec3(_dotSize + dot._Size * _dotGrowth),
            ._Rotation = glm::vec3(0.0f)
        });
        ++dotCount;
    }

    const u32 player { _desk._WiiRemotePlayer };
    std::string cameraText {};

    if(wiiRemote)
        cameraText = std::format("Sees {} {}", dotCount, 1 == dotCount ? "dot" : "dots");
    else if(0 == player)
        cameraText = "No Wii Remote";
    else
        cameraText = std::format("No player {}", player);

    if(!_cameraReadout || cameraText == _shownCameraText)
        return;

    _cameraReadout->GetText().SetString(cameraText, false);
    _shownCameraText = std::move(cameraText);
}

void RetroFuturaGUI::FishtankSettings::followPointer()
{
    if(!_preview)
        return;

    Window* window { GetWindow() };

    if(!window)
        return;

    Surface* surface { window->GetSurface() };

    if(!surface)
        return;

    i32
        mouseX { 0 },
        mouseY { 0 },
        width { 0 },
        height { 0 };
    const bool
        hasPointer { surface->GetMousePosition(mouseX, mouseY) },
        isPressed { PlatformBridge::Input::IsMouseButtonDown(PlatformBridge::MouseButton::Left) };
    surface->GetSize(width, height);

    //The pointer comes top-down, the layout runs bottom-up
    const glm::vec2
        point { static_cast<f32>(mouseX), static_cast<f32>(height - mouseY) },
        previewMiddle { _preview->GetPosition().GetXY() },
        previewHalf { 0.5f * _preview->GetSize().GetXY() };
    const bool isOverPreview { hasPointer && glm::all(glm::lessThanEqual(glm::abs(point - previewMiddle), previewHalf)) };

    //This runs before the widgets take the frame's input, so a box or the bar pressed now tells so by its OnClick later
    //this frame. The drag reads it once it moves
    if(isPressed && !_wasPressed)
    {
        _isPressInPreview = isOverPreview;
        _isDragging = false;
        _pressPoint = point;
        _lastPoint = point;
        _clickedScreen.reset();
        _isSensorBarClicked = false;
    }

    _wasPressed = isPressed;

    if(!isPressed)
    {
        _isPressInPreview = false;
        _isDragging = false;
    }

    //A press that stays put selects what lies under it. Moved past the drag threshold, it drags it
    static constexpr f32 dragThreshold { 4.0f };

    if(_isPressInPreview && hasPointer && (_isDragging || dragThreshold <= glm::distance(point, _pressPoint)))
    {
        if(!_isDragging)
            startGrab();

        _isDragging = true;

        if(Grab::View == _grab)
        {
            const glm::vec2 moved { point - _lastPoint };
            _yaw += moved.x * _turnPerPixel; //dragged across, the desk follows
            _pitch = std::clamp(_pitch - moved.y * _turnPerPixel, -_farthestPitch, _farthestPitch); //dragged up, its front rises
            _isPreviewChanged = true;
        }
        else
            followGrab(point);

        _lastPoint = point;
    }

    if(!isOverPreview)
        return;

    //Turning the wheel away from the user comes closer
    const f32 notches { PlatformBridge::Input::GetWheelDelta()._Y };

    if(0.0f == notches)
        return;

    Window::TakeWheel(surface, WheelParts::Vertical);
    _zoom = std::clamp(_zoom * std::pow(_zoomPerNotch, notches), _minimumZoom, _maximumZoom);
    _isPreviewChanged = true;
}

void RetroFuturaGUI::FishtankSettings::showPreview()
{
    if(!_preview)
        return;

    const glm::vec2 size { _preview->GetSize().GetXY() };

    if(0.0f >= size.x || 0.0f >= size.y)
        return;

    //The desk's middle fills the preview's height at the first zoom, the camera a few half heights away from it
    const f32
        eyeDistance { getEyeDistance() },
        halfHeight { eyeDistance / _eyeDistance };
    const glm::vec3 extent { halfHeight * size.x / size.y, halfHeight, 4.0f * halfHeight };

    if(extent != _shownExtent)
    {
        _preview->SetExtent(extent);
        _shownExtent = extent;
    }

    _preview->SetPerspective(eyeDistance * _preview->GetScale());
    const glm::mat3 view { getViewTurn() };

    if(_isPreviewChanged)
    {
        _isPreviewChanged = false;

        for(uSize index = 0; index < _pieces.size(); ++index)
        {
            const ScreenPiece& piece { _pieces[index] };

            if(!piece._Box || !piece._Picture)
                continue;

            const auto placed { std::ranges::find(_placed, piece._Name, &PlacedScreen::_Name) };
            const bool isPlaced { _placed.end() != placed };
            _preview->ShowWidget(piece._Box->GetName(), isPlaced);
            _preview->ShowWidget(piece._Picture->GetName(), isPlaced && placed->_ShowsRoom && piece._Picture->GetWorld()); //off, the box's dark face shows

            if(!isPlaced)
                continue;

            const glm::vec3 rotation { getRotation(view * glm::mat3(placed->_Right, placed->_Up, placed->GetFacing())) };
            const glm::vec3 pictureMiddle { placed->_LowerLeft + 0.5f * (placed->_Right * placed->_Size.x + placed->_Up * placed->_Size.y) + placed->GetFacing() * _pictureLift };
            _preview->SetPlacement(piece._Box->GetName(), EnvironmentPlacement { ._Position = toPreview(placed->GetBoxMiddle()), ._Size = 0.5f * placed->GetBoxSize(), ._Rotation = rotation });
            _preview->SetPlacement(piece._Picture->GetName(), EnvironmentPlacement { ._Position = toPreview(pictureMiddle), ._Size = glm::vec3(placed->_Size, 1.0f), ._Rotation = rotation });

            if(piece._Number)
                _preview->SetPlacement(piece._Number->GetName(), EnvironmentPlacement { ._Position = toPreview(pictureMiddle + placed->GetFacing() * _pictureLift), ._Size = glm::vec3(placed->_Size, 1.0f), ._Rotation = rotation });

            const glm::vec4 edgeColor { index == _selected && !_isSensorBarSelected ? _selectedEdgeColor : _edgeColor };

            for(const ColorState state : { ColorState::Enabled, ColorState::Hover, ColorState::Clicked })
                piece._Box->GetWireframe().SetColors(std::array { edgeColor }, state);
        }

        if(_sensorBar && _leftLed && _rightLed && !_placed.empty())
        {
            //Tilted up by its tilt, then turned by its angle, as FishtankVR turns the eye out of it
            const f32
                barAngle { glm::radians(_desk._SensorBarAngle) },
                barTilt { glm::radians(_desk._SensorBarTilt) };
            const glm::vec3
                centre { DeskPlacement::GetSensorBarCentre(_desk, _placed.front()) },
                right { DeskPlacement::TurnAroundUp(DeskPlacement::TiltBack(glm::vec3(1.0f, 0.0f, 0.0f), barTilt), barAngle) },
                up { DeskPlacement::TurnAroundUp(DeskPlacement::TiltBack(glm::vec3(0.0f, 1.0f, 0.0f), barTilt), barAngle) },
                front { DeskPlacement::TurnAroundUp(DeskPlacement::TiltBack(glm::vec3(0.0f, 0.0f, 1.0f), barTilt), barAngle) },
                rotation { getRotation(view * glm::mat3(right, up, front)) },
                halfLength { right * (0.5f * _desk._SensorBarWidth) };
            const glm::vec3 ledSize { 0.5f * _ledSide, 0.5f * _ledSide, 0.5f };
            _preview->SetPlacement("SensorBar", EnvironmentPlacement { ._Position = toPreview(centre - front * (0.5f * _sensorBarThickness)), ._Size = glm::vec3(0.5f * _desk._SensorBarWidth + _sensorBarOverhang, 0.5f * _sensorBarThickness, 0.5f * _sensorBarThickness), ._Rotation = rotation });
            _preview->SetPlacement("LeftLed", EnvironmentPlacement { ._Position = toPreview(centre - halfLength + front * 0.5f), ._Size = ledSize, ._Rotation = rotation });
            _preview->SetPlacement("RightLed", EnvironmentPlacement { ._Position = toPreview(centre + halfLength + front * 0.5f), ._Size = ledSize, ._Rotation = rotation });

            for(const ColorState state : { ColorState::Enabled, ColorState::Hover, ColorState::Clicked })
                _sensorBar->GetWireframe().SetColors(std::array { _isSensorBarSelected ? _selectedEdgeColor : _edgeColor }, state);
        }
    }

    //Each picture shows the room through its screen as the preview's camera sees it. The world's units follow the main
    //window's size, so the corners are taken over every frame
    Environment* world { _fishtankVR->findWorld() };
    const std::optional<FishtankVR::WindowScreen> windowScreen { _fishtankVR->findWindowScreen() };

    if(!world || !windowScreen)
        return;

    const glm::vec3 eye { FishtankVR::toWorld(_target + glm::transpose(view) * glm::vec3(0.0f, 0.0f, eyeDistance), *windowScreen, *world) };

    for(const ScreenPiece& piece : _pieces)
    {
        if(!piece._Picture)
            continue;

        const auto placed { std::ranges::find(_placed, piece._Name, &PlacedScreen::_Name) };

        if(_placed.end() == placed)
            continue;

        piece._Picture->SetScreen(FishtankVR::toWorld(placed->_LowerLeft, *windowScreen, *world), FishtankVR::toWorld(placed->GetLowerRight(), *windowScreen, *world), FishtankVR::toWorld(placed->GetUpperLeft(), *windowScreen, *world));
        piece._Picture->SetEye(eye);
    }
}

void RetroFuturaGUI::FishtankSettings::resetView()
{
    //Around every box and the sensor bar
    glm::vec3
        lowest { std::numeric_limits<f32>::max() },
        highest { std::numeric_limits<f32>::lowest() };

    for(const PlacedScreen& placed : _placed)
    {
        const glm::vec3
            middle { placed.GetBoxMiddle() },
            half { 0.5f * placed.GetBoxSize() };

        for(const f32 x : { -1.0f, 1.0f })
        {
            for(const f32 y : { -1.0f, 1.0f })
            {
                for(const f32 z : { -1.0f, 1.0f })
                {
                    const glm::vec3 corner { middle + placed._Right * (x * half.x) + placed._Up * (y * half.y) + placed.GetFacing() * (z * half.z) };
                    lowest = glm::min(lowest, corner);
                    highest = glm::max(highest, corner);
                }
            }
        }
    }

    if(!_placed.empty())
    {
        const glm::vec3 barCentre { DeskPlacement::GetSensorBarCentre(_desk, _placed.front()) };
        lowest = glm::min(lowest, barCentre);
        highest = glm::max(highest, barCentre);
    }

    if(glm::any(glm::greaterThan(lowest, highest)))
        return; //nothing placed

    //From where a viewer facing the sensor bar would be, looking down onto the desk
    _target = 0.5f * (lowest + highest);
    _radius = std::max(0.5f * glm::length(highest - lowest), 100.0f);
    _yaw = -_desk._SensorBarAngle;
    _pitch = 25.0f;
    _zoom = 1.0f;
    _isPreviewChanged = true;
}

void RetroFuturaGUI::FishtankSettings::startGrab()
{
    const bool
        isShiftDown { PlatformBridge::Input::IsKeyDown(PB_KEY_SHIFT_L) || PlatformBridge::Input::IsKeyDown(PB_KEY_SHIFT_R) },
        isControlDown { PlatformBridge::Input::IsKeyDown(PB_KEY_CONTROL_L) || PlatformBridge::Input::IsKeyDown(PB_KEY_CONTROL_R) };
    _grab = Grab::View;
    _grabbedScreen.reset();
    _isSensorBarGrabbed = false;

    if(_isSensorBarClicked)
        _isSensorBarGrabbed = true;
    else if(_clickedScreen && _pieces.size() > *_clickedScreen)
        _grabbedScreen = _clickedScreen;
    else
        return; //the empty space goes around the desk

    //The main screen is the desk's origin. It only leans back, else dragging it goes around the desk
    const bool isMain { _grabbedScreen && _pieces[*_grabbedScreen]._Name == _mainName };

    if(isControlDown && isShiftDown)
        _grab = Grab::Tilt;
    else if(isMain)
        _grab = Grab::View;
    else if(isControlDown)
        _grab = Grab::Turn;
    else if(isShiftDown)
        _grab = Grab::Lift;
    else
        _grab = Grab::Move;

    if(Grab::View == _grab)
    {
        _grabbedScreen.reset();
        return;
    }

    if(_isSensorBarGrabbed)
    {
        if(_placed.empty())
        {
            _grab = Grab::View;
            return;
        }

        _grabStart = DeskPlacement::GetSensorBarCentre(_desk, _placed.front());
        _grabStartAngle = _desk._SensorBarAngle;
        _grabStartTilt = _desk._SensorBarTilt;
    }
    else
    {
        const std::string& name { _pieces[*_grabbedScreen]._Name };
        const auto screen { std::ranges::find(_desk._Screens, name, &DeskScreen::_Name) };
        const auto placed { std::ranges::find(_placed, name, &PlacedScreen::_Name) };

        if(_desk._Screens.end() == screen || _placed.end() == placed)
        {
            _grab = Grab::View;
            return;
        }

        _grabStart = placed->GetBoxMiddle();
        _grabStartAngle = screen->_Angle;
        _grabStartTilt = screen->_Tilt;
    }

    if(Grab::Move != _grab && Grab::Lift != _grab)
        return;

    //It moves along a level plane through its middle, or lifted along an upright one facing the camera
    const std::optional<PointerRay> ray { getPointerRay(_pressPoint) };

    if(!ray)
    {
        _grab = Grab::View;
        return;
    }

    glm::vec3 towardCamera { ray->_Origin - _grabStart };
    towardCamera.y = 0.0f;
    _grabPlaneNormal = Grab::Move == _grab ? glm::vec3(0.0f, 1.0f, 0.0f) : (0.001f < glm::length(towardCamera) ? glm::normalize(towardCamera) : glm::vec3(0.0f, 0.0f, 1.0f));
    const f32 across { glm::dot(ray->_Direction, _grabPlaneNormal) };

    if(0.0001f > std::abs(across))
    {
        _grab = Grab::View; //the plane is seen edge-on, so the pointer can't move along it
        return;
    }

    _grabPoint = ray->_Origin + ray->_Direction * (glm::dot(_grabStart - ray->_Origin, _grabPlaneNormal) / across);
}

void RetroFuturaGUI::FishtankSettings::followGrab(const glm::vec2& point)
{
    const bool isAltDown { PlatformBridge::Input::IsKeyDown(PB_KEY_ALT_L) || PlatformBridge::Input::IsKeyDown(PB_KEY_ALT_R) };
    const std::string name { _grabbedScreen && _pieces.size() > *_grabbedScreen ? _pieces[*_grabbedScreen]._Name : std::string() };
    const auto screen { std::ranges::find(_desk._Screens, name, &DeskScreen::_Name) };

    if(!_isSensorBarGrabbed && _desk._Screens.end() == screen)
        return;

    //Positions to a tenth of a mm and angles to a tenth of a degree, so the fields stay readable
    const auto roundPlace = [](const glm::vec3& place) { return glm::round(place * 10.0f) / 10.0f; };
    const auto roundAngle = [](const f32 angle) { return std::round(angle * 10.0f) / 10.0f; };

    switch(_grab)
    {
        case Grab::Move:
        case Grab::Lift:
        {
            const std::optional<PointerRay> ray { getPointerRay(point) };

            if(!ray)
                return;

            const f32 across { glm::dot(ray->_Direction, _grabPlaneNormal) };

            if(0.0001f > std::abs(across))
                return;

            const glm::vec3 onPlane { ray->_Origin + ray->_Direction * (glm::dot(_grabPoint - ray->_Origin, _grabPlaneNormal) / across) };
            glm::vec3 moved { onPlane - _grabPoint };
            moved = Grab::Move == _grab ? glm::vec3(moved.x, 0.0f, moved.z) : glm::vec3(0.0f, moved.y, 0.0f);
            glm::vec3 place { _grabStart + moved };

            if(_isSensorBarGrabbed)
            {
                _desk._SensorBarPosition = roundPlace(isAltDown ? place : snapSensorBar(place, Grab::Lift == _grab));
                break;
            }

            screen->_Position = roundPlace(isAltDown ? place : snapBox(name, place, Grab::Lift == _grab));
        } break;

        case Grab::Turn:
        {
            //Dragged right, the front turns to the right
            f32 angle { std::remainder(_grabStartAngle + (point.x - _pressPoint.x) * _turnPerPixelDragged, 360.0f) };
            angle = isAltDown ? roundAngle(angle) : snapAngle(angle, name);

            if(_isSensorBarGrabbed)
                _desk._SensorBarAngle = angle;
            else
                screen->_Angle = angle;
        } break;

        case Grab::Tilt:
        {
            //Dragged up, the top leans back
            f32 tilt { std::clamp(_grabStartTilt + (point.y - _pressPoint.y) * _tiltPerPixelDragged, -90.0f, 90.0f) };
            tilt = isAltDown ? roundAngle(tilt) : snapStep(tilt);

            if(_isSensorBarGrabbed)
                _desk._SensorBarTilt = tilt;
            else
                screen->_Tilt = tilt;
        } break;

        case Grab::View:
            return;
    }

    placeDesk();

    if(_isSensorBarGrabbed)
        showTrackerFields();
    else
        showScreenFields();
}

void RetroFuturaGUI::FishtankSettings::identify()
{
    _badges.clear();
    Window* host { _fishtankVR->_window };

    if(!host)
        return;

    //A badge on each screen, and the same number on its box
    for(uSize index = 0; index < _pieces.size(); ++index)
    {
        const ScreenPiece& piece { _pieces[index] };
        const Screen* screen { ScreenManager::GetScreen(piece._Name) };

        if(!screen)
            continue;

        _badges.push_back(std::make_unique<ScreenBadge>(*host, *screen, index + 1));

        if(!piece._Number || !_preview)
            continue;

        _preview->ShowWidget(piece._Number->GetName(), true);
    }

    _identifyStart = std::chrono::steady_clock::now();
}

void RetroFuturaGUI::FishtankSettings::arrangeAsTheSystem()
{
    const Screen* mainScreen { ScreenManager::GetScreen(_mainName) };

    if(!mainScreen)
        return;

    _desk = DeskPlacement::ArrangeAsTheSystem(_desk, *mainScreen);
    placeDesk();
    showScreenFields();
}

void RetroFuturaGUI::FishtankSettings::placeDesk()
{
    if(const Screen* mainScreen { ScreenManager::GetScreen(_mainName) })
        _placed = DeskPlacement::Place(_desk, *mainScreen);

    _shownDesk = DeskLayout::Write("", _desk);
    _isPreviewChanged = true;
    _fishtankVR->showDesk(&_desk);
}

std::optional<RetroFuturaGUI::FishtankSettings::PointerRay> RetroFuturaGUI::FishtankSettings::getPointerRay(const glm::vec2& windowPoint) const
{
    if(!_preview)
        return std::nullopt;

    const f32 scale { _preview->GetScale() };

    if(0.0f >= scale)
        return std::nullopt;

    //The preview's plane through its middle spans its rectangle exactly, its camera in front of the middle
    const glm::vec3
        onPlane { glm::vec2(windowPoint - _preview->GetPosition().GetXY()) / scale, 0.0f },
        eye { 0.0f, 0.0f, getEyeDistance() };
    const glm::mat3 toDesk { glm::transpose(getViewTurn()) };
    return PointerRay { ._Origin = _target + toDesk * eye, ._Direction = glm::normalize(toDesk * (onPlane - eye)) };
}

glm::vec3 RetroFuturaGUI::FishtankSettings::snapBox(const std::string& name, const glm::vec3& middle, const bool isLifting) const
{
    const auto moved { std::ranges::find(_placed, name, &PlacedScreen::_Name) };

    if(_placed.end() == moved)
        return middle;

    const std::array<glm::vec3, 3> axes { moved->_Right, moved->_Up, moved->GetFacing() };
    const glm::vec3 half { 0.5f * moved->GetBoxSize() };
    glm::vec3 snapped { middle };

    //Along each of the box's axes the drag moves it on: the nearest face of a neighbour's that is parallel to one of its own
    for(glm::length_t axis = 0; 3 > axis; ++axis)
    {
        const glm::vec3& direction { axes[axis] };

        if((0.7f < std::abs(direction.y)) != isLifting)
            continue;

        std::optional<f32> nearest {};

        for(const PlacedScreen& other : _placed)
        {
            if(other._Name == name)
                continue;

            const std::array<glm::vec3, 3> otherAxes { other._Right, other._Up, other.GetFacing() };
            const glm::vec3
                otherHalf { 0.5f * other.GetBoxSize() },
                apart { other.GetBoxMiddle() - middle };
            const f32 along { glm::dot(apart, direction) };

            //How far the two middles lie apart across the axis, and how far their faces reach there
            const f32 across { glm::length(apart - direction * along) };

            for(glm::length_t otherAxis = 0; 3 > otherAxis; ++otherAxis)
            {
                if(0.999f > std::abs(glm::dot(direction, otherAxes[otherAxis])))
                    continue;

                const f32 reach { glm::length(glm::vec2(half[(axis + 1) % 3], half[(axis + 2) % 3])) + glm::length(glm::vec2(otherHalf[(otherAxis + 1) % 3], otherHalf[(otherAxis + 2) % 3])) };

                for(const f32 side : { -1.0f, 1.0f })
                {
                    for(const f32 otherSide : { -1.0f, 1.0f })
                    {
                        const f32 shift { along + otherSide * otherHalf[otherAxis] - side * half[axis] };

                        if(_snapDistance <= std::abs(shift))
                            continue;

                        //Faces meeting each other snap only where the boxes stand side by side. Level faces snap anywhere
                        if(side != otherSide && reach + _snapDistance < across)
                            continue;

                        if(nearest && std::abs(*nearest) <= std::abs(shift))
                            continue;

                        nearest = shift;
                    }
                }
            }
        }

        if(nearest)
            snapped += direction * *nearest;
    }

    return snapped;
}

glm::vec3 RetroFuturaGUI::FishtankSettings::snapSensorBar(const glm::vec3& centre, const bool isLifting) const
{
    glm::vec3 snapped { centre };
    f32 nearest { std::numeric_limits<f32>::max() };

    //On a box's top or below its bottom, along the front edge's middle. Moved across the desk, the height follows the edge
    for(const PlacedScreen& other : _placed)
    {
        const glm::vec3
            half { 0.5f * other.GetBoxSize() },
            middle { other.GetBoxMiddle() },
            facing { other.GetFacing() };

        for(const f32 side : { -1.0f, 1.0f })
        {
            const glm::vec3 onEdge { middle + other._Up * (side * (half.y + 0.5f * _sensorBarThickness)) + facing * half.z };
            const glm::vec3 apart { onEdge - centre };
            const f32 distance { isLifting ? glm::length(apart) : glm::length(glm::vec2(apart.x, apart.z)) };

            if(_snapDistance <= distance)
                continue;

            const f32 score { distance + std::abs(apart.y) }; //of an edge's two places, the nearer in height

            if(nearest <= score)
                continue;

            nearest = score;
            snapped = onEdge;
        }
    }

    return snapped;
}

f32 RetroFuturaGUI::FishtankSettings::snapAngle(const f32 angle, std::string_view name) const
{
    //Parallel to a neighbour, square to it or turned round from it
    for(const PlacedScreen& other : _placed)
    {
        if(other._Name == name)
            continue;

        const auto screen { std::ranges::find(_desk._Screens, other._Name, &DeskScreen::_Name) };
        const f32 otherAngle { _desk._Screens.end() == screen || other._Name == _mainName ? 0.0f : screen->_Angle };

        for(const f32 turn : { 0.0f, 90.0f, -90.0f, 180.0f })
        {
            const f32 candidate { std::remainder(otherAngle + turn, 360.0f) };

            if(_snapAngle > std::abs(std::remainder(angle - candidate, 360.0f)))
                return candidate;
        }
    }

    return snapStep(angle);
}

f32 RetroFuturaGUI::FishtankSettings::snapStep(const f32 angle)
{
    return std::round(angle / _angleStep) * _angleStep;
}

f32 RetroFuturaGUI::FishtankSettings::getEyeDistance() const
{
    return _eyeDistance * _radius * _viewMargin / _zoom;
}

std::optional<f32> RetroFuturaGUI::FishtankSettings::readNumber(const NumberField field) const
{
    TextBox* textBox { _fields[static_cast<uSize>(field)] };

    if(!textBox)
        return std::nullopt;

    std::string_view text { textBox->GetText().GetString() };

    while(!text.empty() && ' ' == text.front())
        text.remove_prefix(1);

    while(!text.empty() && ' ' == text.back())
        text.remove_suffix(1);

    //Empty, a size is the monitor's own
    const bool isSize { NumberField::DiagonalSize == field || NumberField::AspectRatio == field };

    if(text.empty())
        return isSize ? std::optional<f32>(0.0f) : std::nullopt;

    f32 value { 0.0f };
    const std::from_chars_result result { std::from_chars(text.data(), text.data() + text.size(), value) };

    if(std::errc {} != result.ec || text.data() + text.size() != result.ptr || !std::isfinite(value))
        return std::nullopt;

    switch(field)
    {
        case NumberField::DiagonalSize:
        case NumberField::AspectRatio:
        case NumberField::FrameLeft:
        case NumberField::FrameRight:
        case NumberField::FrameTop:
        case NumberField::FrameBottom:
        case NumberField::Depth:
            return 0.0f > value ? std::nullopt : std::optional<f32>(value);

        case NumberField::SensorBarWidth:
            return 1.0f > value ? std::nullopt : std::optional<f32>(value); //the distance is worked out from it

        default:
            break;
    }

    return value;
}

void RetroFuturaGUI::FishtankSettings::showNumber(const NumberField field, const f32 value)
{
    TextBox* textBox { _fields[static_cast<uSize>(field)] };

    if(!textBox)
        return;

    textBox->GetText().SetString(formatNumber(value), false);
}

RetroFuturaGUI::DeskScreen* RetroFuturaGUI::FishtankSettings::findSelectedScreen()
{
    if(_pieces.size() <= _selected)
        return nullptr;

    const auto found { std::ranges::find(_desk._Screens, _pieces[_selected]._Name, &DeskScreen::_Name) };
    return _desk._Screens.end() == found ? nullptr : &*found;
}

bool RetroFuturaGUI::FishtankSettings::isMainSelected() const
{
    return _pieces.size() > _selected && _pieces[_selected]._Name == _mainName;
}

glm::mat3 RetroFuturaGUI::FishtankSettings::getViewTurn() const
{
    //Gone around the desk by the yaw first, then looking down onto it by the pitch
    return glm::mat3(glm::rotate(glm::mat4(1.0f), glm::radians(_pitch), glm::vec3(1.0f, 0.0f, 0.0f)) * glm::rotate(glm::mat4(1.0f), glm::radians(_yaw), glm::vec3(0.0f, 1.0f, 0.0f)));
}

glm::vec3 RetroFuturaGUI::FishtankSettings::toPreview(const glm::vec3& deskPoint) const
{
    return getViewTurn() * (deskPoint - _target);
}

glm::vec3 RetroFuturaGUI::FishtankSettings::getRotation(const glm::mat3& axes)
{
    f32
        angleZ { 0.0f },
        angleY { 0.0f },
        angleX { 0.0f };
    glm::extractEulerAngleZYX(glm::mat4(axes), angleZ, angleY, angleX);
    return glm::degrees(glm::vec3(angleX, angleY, angleZ));
}

std::string_view RetroFuturaGUI::FishtankSettings::getOrientationText(const ScreenOrientation orientation)
{
    switch(orientation)
    {
        case ScreenOrientation::Portrait:
            return "Portrait";

        case ScreenOrientation::LandscapeFlipped:
            return "Landscape flipped";

        case ScreenOrientation::PortraitFlipped:
            return "Portrait flipped";

        case ScreenOrientation::Landscape:
            break;
    }

    return "Landscape";
}

std::string RetroFuturaGUI::FishtankSettings::formatNumber(const f32 value)
{
    return std::format("{}", 0.0f == value ? 0.0f : value); //no -0
}