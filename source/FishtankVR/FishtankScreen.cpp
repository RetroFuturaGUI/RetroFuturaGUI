#include "FishtankScreen.hpp"
#include "Environment.hpp"
#include "Lasagna.hpp"
#include "Scene.hpp"
#include "SceneLoader.hpp"
#include "Surface.hpp"
#include "Window.hpp"
#include <array>

RetroFuturaGUI::FishtankScreen::FishtankScreen(Window& host, const Screen& screen, Environment& world)
    : _host(&host), _screenName(screen.GetName())
{
    //The window and its widgets are made with its own context current, which goes back to the one current before
    Surface* previous { Surface::GetCurrent() };
    const ScreenRectangle& rectangle { screen.GetRectangle() };
    _window = std::unique_ptr<Window>(new Window("FishtankVR " + _screenName, rectangle._Size.x, rectangle._Size.y, Window::WindowRole::Companion));

    if(!_window->_window)
    {
        Surface::MakeCurrent(previous);
        return;
    }

    Surface::MakeCurrent(_window->_window);

    //Black and square, as a screen with nothing on it: the room shows on it, and nothing of the app's looks
    _window->GetBackground().SetColors(std::array { glm::vec4(0.0f, 0.0f, 0.0f, 1.0f) }, ColorState::Enabled);
    _window->GetBackground().SetCornerRadii(glm::vec4(0.0f));
    _window->GetBorder().SetWidth(0.0f);
    _window->GetBorder().SetCornerRadii(glm::vec4(0.0f));

    buildScene(world);
    Fill(screen);
    _window->setNativeOwner(&host); //out of the taskbar, and minimized with the host
    _window->_showAfterDraw = true;
    host.addCompanion(*_window);
    Surface::MakeCurrent(previous);
}

RetroFuturaGUI::FishtankScreen::~FishtankScreen()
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

    closeScene();
    _window.reset();

    if(previous == own)
        return;

    Surface::MakeCurrent(previous);
}

void RetroFuturaGUI::FishtankScreen::buildScene(Environment& world)
{
    _scene = SceneLoader::CreateScene("FishtankVR " + _screenName, _window.get());

    if(!_scene)
        return;

    _scene->SetLasagnaAxis(AxisDefinition { ._RowDefinition = { 1.0f }, ._ColumnDefinition = { 1.0f }, ._LayerDefinition = { 1.0f } }, _window->GetProjection());
    _window->AddScene(_scene.get());
    Lasagna* lasagna { _scene->GetRootContainer<Lasagna>() };

    if(!lasagna)
        return;

    _view = lasagna->AddWidget<EnvironmentView>("Room", CellPlacement { ._Row = 0, ._Column = 0, ._Layer = 0, ._SizingMode = SizingMode::FILL, ._RowSpan = 1, ._ColSpan = 1, ._LayerSpan = 1, ._Padding = 0.0f });
    EnvironmentView* view { _view.Get() };

    if(!view)
        return;

    view->SetWorld(&world);
}

void RetroFuturaGUI::FishtankScreen::closeScene()
{
    if(!_scene)
        return;

    _window->RemoveScene(_scene.get());
    SceneLoader::UnregisterScene(SceneLoader::GetSceneID(_scene->GetName()));
    _scene.reset();
}

const std::string& RetroFuturaGUI::FishtankScreen::GetScreenName() const
{
    return _screenName;
}

void RetroFuturaGUI::FishtankScreen::Fill(const Screen& screen)
{
    if(!_window)
        return;

    if(!_window->_window)
        return;

    const ScreenRectangle& rectangle { screen.GetRectangle() };

    if(rectangle._Position == _filled._Position && rectangle._Size == _filled._Size)
        return;

    _filled = rectangle;

    //A pixel taller than the screen, past its bottom edge. Covering a monitor exactly, a GL window is taken for exclusive
    //fullscreen by some drivers, which then show its frames on the main window's screen when that is maximized too
    _window->SetWindowSize(rectangle._Size.x, rectangle._Size.y + _driverFullscreenMargin);
    _window->_window->SetPosition(rectangle._Position.x, rectangle._Position.y);
}

void RetroFuturaGUI::FishtankScreen::SetView(const glm::vec3& lowerLeft, const glm::vec3& lowerRight, const glm::vec3& upperLeft, const glm::vec3& eye)
{
    EnvironmentView* view { _view.Get() };

    if(!view)
        return;

    view->SetScreen(lowerLeft, lowerRight, upperLeft);
    view->SetEye(eye);
}