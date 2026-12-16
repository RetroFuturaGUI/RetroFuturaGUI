#include "ScreenBadge.hpp"
#include "FontManager.hpp"
#include "Label.hpp"
#include "Lasagna.hpp"
#include "Scene.hpp"
#include "SceneLoader.hpp"
#include "Surface.hpp"
#include "Window.hpp"
#include <array>
#include <format>

RetroFuturaGUI::ScreenBadge::ScreenBadge(Window& host, const Screen& screen, const uSize number)
    : _host(&host)
{
    //The window and its widgets are made with its own context current, which goes back to the one current before
    Surface* previous { Surface::GetCurrent() };
    _window = std::unique_ptr<Window>(new Window(std::format("ScreenBadge {}", screen.GetName()), _size.x, _size.y, Window::WindowRole::Companion));

    if(!_window->_window)
    {
        Surface::MakeCurrent(previous);
        return;
    }

    Surface::MakeCurrent(_window->_window);
    _window->GetBackground().SetColors(std::array { glm::vec4(0.08f, 0.08f, 0.12f, 0.95f) }, ColorState::Enabled);
    _window->GetBackground().SetCornerRadii(glm::vec4(12.0f));
    _window->GetBorder().SetCornerRadii(glm::vec4(12.0f));
    _window->GetBorder().SetWidth(2.0f);
    _window->GetBorder().SetColors(std::array { glm::vec4(0.35f, 0.65f, 1.0f, 1.0f) }, ColorState::Enabled);
    buildScene(number, screen.GetName());

    const ScreenRectangle& rectangle { screen.GetRectangle() };
    _window->_window->SetPosition(rectangle._Position.x + _edgeDistance, rectangle._Position.y + rectangle._Size.y - _edgeDistance - _size.y);
    _window->setNativeOwner(&host); //out of the taskbar, and minimized with the host
    _window->_showAfterDraw = true;
    host.addCompanion(*_window);
    Surface::MakeCurrent(previous);
}

RetroFuturaGUI::ScreenBadge::~ScreenBadge()
{
    if(!_window)
        return;

    //During shutdown the host may be gone already
    if(Window::isLiveWindow(_host))
        _host->removeCompanion(*_window);

    Surface* previous { Surface::GetCurrent() };
    Surface* own { _window->_window };

    if(own)
        Surface::MakeCurrent(own);

    if(_scene)
    {
        _window->RemoveScene(_scene.get());
        SceneLoader::UnregisterScene(SceneLoader::GetSceneID(_scene->GetName()));
        _scene.reset();
    }

    _window.reset();

    if(previous == own)
        return;

    Surface::MakeCurrent(previous);
}

void RetroFuturaGUI::ScreenBadge::buildScene(const uSize number, std::string_view name)
{
    _scene = SceneLoader::CreateScene(std::format("ScreenBadge {}", name), _window.get());

    if(!_scene)
        return;

    _scene->SetLasagnaAxis(AxisDefinition { ._RowDefinition = { 0.7f, 0.3f }, ._ColumnDefinition = { 1.0f }, ._LayerDefinition = { 1.0f } }, _window->GetProjection());
    _window->AddScene(_scene.get());
    Lasagna* lasagna { _scene->GetRootContainer<Lasagna>() };

    if(!lasagna)
        return;

    //The number large, the system's name for the screen small below it
    const std::array<std::string, 2> texts { std::format("{}", number), std::string(name) };
    const std::array<f32, 2> fontSizes { 96.0f, 18.0f };

    for(uSize row = 0; row < texts.size(); ++row)
    {
        Label* label { lasagna->AddWidget<Label>(std::format("Line{}", row), CellPlacement { ._Row = static_cast<u32>(row), ._Column = 0, ._Layer = 0, ._SizingMode = SizingMode::FILL, ._RowSpan = 1, ._ColSpan = 1, ._LayerSpan = 1, ._Padding = 4.0f }) };

        if(!label)
            continue;

        label->GetText().SetFontFamily(FontManager::GetDefaultFontFamily(), fontSizes[row], FontSizeUnit::Points, PlatformBridge::Fonts::Slant::Roman, 0 == row ? PlatformBridge::Fonts::Weight::Bold : PlatformBridge::Fonts::Weight::Normal);
        label->GetText().SetAlignment(TextAlignment::Center);
        label->GetText().SetColors(std::array { glm::vec4(1.0f) }, ColorState::Enabled);
        label->GetText().SetString(texts[row], false);
    }
}