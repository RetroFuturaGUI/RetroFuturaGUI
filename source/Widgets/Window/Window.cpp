#include "Window.hpp"
#include "Surface.hpp"
#include "Scene.hpp"
#include "WindowTab.hpp"
#include "ContextObjects.hpp"
#include "ShaderManager.hpp"
#include "AudioPlayback.hpp"
#include "FormulaGrid.hpp"
#include "Math.hpp"
#include "FontManager.hpp"
#include <print>

RetroFuturaGUI::Window::Window(std::string_view name, const i32 width, const i32 height)
: Window(name, width, height, WindowRole::Normal)
{
}

RetroFuturaGUI::Window::Window(std::string_view name, const i32 width, const i32 height, const WindowRole role)
: _width(width), _height(height), _name(name)
{
    _role = role;
    _opacity.Jump(1.0f);
    createWindow();

    //Docking previews and popups are never docking targets
    if(WindowRole::Normal == _role)
        getAllWindows().push_back(this);
}

RetroFuturaGUI::Window::~Window()
{
    //Popups go from the top down, the reverse of how they opened, which a vector's own destruction wouldn't do. Their results
    //don't go out: the slots may be gone by now.
    while(!_popups.empty())
        _popups.pop_back();

    _fadingPopups.clear();

    if(_dockSnap._Tab && isRegisteredWindowTab(_dockSnap._Tab))
        _dockSnap._Tab->hideDropPreview();

    std::erase(getAllWindows(), this);
    Undock();

    if(!_window)
        return;

    //The background's and the border's GL objects belong to this window's context, so they go while it still exists and is current.
    //A background picture is ResourceManager's and stays
    Surface::MakeCurrent(_window);
    ContextObject::DeletePending(_window);
    _background.reset();
    _border.reset();
    _shapeCut.reset();

    //A later window must not try to share with a destroyed one. Another window of the share group takes over, so later windows
    //still share with the ones left, and glyphs still have a context
    if(_shareWindow == _window)
    {
        _shareWindow = getAllWindows().empty() ? nullptr : getAllWindows().front()->_window;
        FontManager::SetUploadContext(_shareWindow);
    }

    Surface::Destroy(_window);
    ContextObject::ForgetContext(_window); //its VAOs and framebuffers went with it
}

void RetroFuturaGUI::Window::fadeIn()
{
    if(!_window)
        return;

    if(!_window->IsVisible())
        _opacity.Jump(0.0f);

    _opacity.Set(1.0f, Transitions::Resolve(_transitionSettings, TransitionProperty::Opacity));
    applyOpacity();
}

void RetroFuturaGUI::Window::fadeOut()
{
    _opacity.Set(0.0f, Transitions::Resolve(_transitionSettings, TransitionProperty::Opacity));
    applyOpacity();
}

bool RetroFuturaGUI::Window::isFadedOut() const
{
    return 0.0f >= _opacity.Get();
}

void RetroFuturaGUI::Window::applyOpacity()
{
    if(!_window)
        return;

    const f32 opacity { _opacity.Get() };

    if(opacity == _appliedOpacity)
        return;

    _appliedOpacity = opacity;
    _window->SetOpacity(opacity);
}

bool RetroFuturaGUI::Window::isHiddenOnScreen() const
{
    if(!_window)
        return true;

    if(IsInTab())
        return false;

    return !_window->IsVisible() || _window->IsMinimized();
}

bool RetroFuturaGUI::Window::WindowShouldClose()
{
    if(!_window)
        return true;

    refuseCloseWhileBlocked();
    const bool isClosing { _window->ShouldClose() };

    //Written once as it is asked to close, before the app destroys it, so the file still has it where it was
    if(isClosing && !_wasCloseRequested && WindowRole::Normal == _role)
    {
        _wasCloseRequested = true;
        SaveLayout();
    }

    return isClosing;
}

void RetroFuturaGUI::Window::Interact()
{
    if(!_window)
        return;

    //Another window may have interacted last, and the GL calls of a slot below have to land in this window's context
    Surface::MakeCurrent(_window);

    //The layout file, read on the first frame and written when the last one changed it, by the first window even in a tab
    if(!getAllWindows().empty() && this == getAllWindows().front())
    {
        loadLayoutOnce();
        saveLayoutIfChanged();
        followSelection();
    }

    if(IsInTab())
        return;

    resetShownTabs(); //before the content, whose WindowTabs mark themselves shown again as they interact, nested ones too

    pollInput();
    emitDroppedFiles(); //before the scenes, so a slot's changes show in this frame
    updateSize(); //so the widgets test the pointer against the new layout
    interactContent();
    setCursorIcon(); //after the content, whose widgets ask for their icons while they interact
    interactPopups();
    followScreen();
    interactCompanions();
}

void RetroFuturaGUI::Window::Update()
{
    if(!_window)
        return;

    Surface::MakeCurrent(_window); //a widget's update may upload a texture, like a video's next picture

    //Not drawn last frame means its tab didn't show
    followFlavors();
    _isHidden = !_isDrawnSinceUpdate || isHiddenOnScreen();
    _isDrawnSinceUpdate = false;
    followMinimize(); //before the layout file notices the minimize, so it saves the window undocked
    watchLayout();

    //Once per frame, for every playback, those no widget holds too
    if(!getAllWindows().empty() && this == getAllWindows().front())
    {
        Math::startFrame();
        AudioPlayback::UpdateAll();
        FormulaGrid::updateAll();
    }

    {
        const Transitions::InstantScope instant { _isHidden }; //a hidden window's widgets arrive where they are going at once
        updateLasagna();

        //Every active scene, those hidden while the window sits in a tab too
        for(Scene* scene : _scenes)
        {
            if(!scene)
                continue;

            scene->Update();
        }
    }

    updatePopups();
    updateCompanions();
}

void RetroFuturaGUI::Window::Draw()
{
    if(!_window)
        return;

    if(IsInTab())
        return; //the window holding its WindowTab draws it

    //Another window may have drawn last, and every GL call below has to land in this window's context
    Surface::MakeCurrent(_window);
    ContextObject::DeletePending(_window); //VAOs and framebuffers of objects destroyed while another window's context was current

    //A popup over the one screen (Android) draws over the window under it, so it keeps its colors and starts with a fresh depth only
    glClear(_window->IsOverlay() ? GL_DEPTH_BUFFER_BIT : GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    //Color blends as usual. Alpha only ever adds up, so a semi-transparent widget on the opaque background leaves the window
    //opaque there, instead of lowering its alpha and letting the desktop show through. The result is premultiplied by alpha,
    //which is what the compositor expects of a transparent framebuffer.
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    updateProjection();

    {
        const Transitions::InstantScope instant { _isHidden }; //what changed while it was hidden shows at once
        drawContent();
    }

    _isDrawnSinceUpdate = true;
    _window->SwapBuffers();

    if(_showAfterDraw)
    {
        _showAfterDraw = false;

        if(WindowRole::Popup == _role)
            fadeIn(); //a popup fades in as it first shows

        _window->Show();
    }

    applyOpacity();

    Surface::PollEvents();
    refuseCloseWhileBlocked();
    followCursor(); //before the docking, which looks at where the window is now
    followDocking(); //After the scenes, because a window bar may have dragged this window while it interacted
    updateDockSnap();
    fadeDockPreview();
    drawPopups();
    drawCompanions();
}

void RetroFuturaGUI::Window::SetWindowSize(i32 width, i32 height)
{
    SetWidth(width);
    SetHeight(height);
}

glm::ivec2 RetroFuturaGUI::Window::GetWindowSize() const
{
    return glm::ivec2(GetWidth(), GetHeight());
}

void RetroFuturaGUI::Window::SetWidth(i32 width)
{
    if(!_window)
        return;

    if(IsInTab())
    {
        _untabbedSize.x = width;
        return;
    }

    _width = width;
    _window->SetSize(_width, _height);
}

i32 RetroFuturaGUI::Window::GetWidth() const
{
    if(IsInTab())
        return _untabbedSize.x;

    return _width;
}

void RetroFuturaGUI::Window::SetHeight(i32 height)
{
    if(!_window)
        return;

    if(IsInTab())
    {
        _untabbedSize.y = height;
        return;
    }

    _height = height;
    _window->SetSize(_width, _height);
}

i32 RetroFuturaGUI::Window::GetHeight() const
{
    if(IsInTab())
        return _untabbedSize.y;

    return _height;
}

void RetroFuturaGUI::Window::SetWindowTitle(std::string_view title)
{
    if(!_window)
        return;

    _windowTitle = title;
    followSceneTitles();
}

const std::string& RetroFuturaGUI::Window::GetWindowTitle() const
{
    return _windowTitle;
}

const std::string& RetroFuturaGUI::Window::GetShownTitle() const
{
    return _shownTitle;
}

bool RetroFuturaGUI::Window::followSceneTitles()
{
    if(!_window)
        return false;

    //The last scene in the draw order that has a title gives the window's, so a scene swapped in for the content shows its own.
    std::string_view title { _windowTitle };

    for(const Scene* scene : _scenes)
    {
        if(!scene)
            continue;

        if(!scene->GetTitle().empty())
            title = scene->GetTitle();
    }

    if(title == _shownTitle)
        return false;

    _shownTitle = title;
    _window->SetTitle(_shownTitle);

    for(Scene* scene : _scenes)
    {
        if(!scene)
            continue;

        scene->emitTitleChange(_shownTitle);
    }

    return true;
}

RetroFuturaGUI::Surface* RetroFuturaGUI::Window::GetSurface() const
{
    return _window;
}

RetroFuturaGUI::Projection* RetroFuturaGUI::Window::GetProjection() const
{
    return &*_projection;
}

const std::string& RetroFuturaGUI::Window::GetName() const
{
    return _name;
}

const RetroFuturaGUI::IHierarchyNode* RetroFuturaGUI::Window::GetParent() const
{
    return nullptr;
}

void RetroFuturaGUI::Window::ToggleMaximize()
{
    if(!_window)
        return;

    if(IsMaximized())
        _window->Restore();
    else
        _window->Maximize();
}

void RetroFuturaGUI::Window::Minimize()
{
    if(!_window)
        return;

    _window->Minimize();
}

void RetroFuturaGUI::Window::CloseWindow()
{
    if(!_window)
        return;

    _window->SetShouldClose(true);
}

bool RetroFuturaGUI::Window::IsMaximized() const
{
    if(!_window)
        return false;

    return _window->IsMaximized();
}

RetroFuturaGUI::Window* RetroFuturaGUI::Window::FromSurface(Surface* surface)
{
    if(!surface)
        return nullptr;

    return static_cast<Window*>(surface->GetUserPointer());
}

void RetroFuturaGUI::Window::createWindow()
{
    //A docking preview shows only once it is placed, stays above the windows it previews and never takes the focus. A popup
    //shows once it is centered and has drawn, and takes the focus then. A companion shows once placed and drawn, and leaves
    //the focus where it is.
    //Shares GL objects with the first window, so the shaders compiled once below and the fonts and images loaded there work in this one too.
    //VAOs are never shared, so a widget still has to be built, drawn and destroyed with its own window's context current.
    _shownTitle = _windowTitle;
    _window = Surface::Create(SurfaceSettings
    {
        ._Width = _width,
        ._Height = _height,
        ._Title = _windowTitle,
        ._IsVisible = WindowRole::Normal == _role,
        ._IsFloating = WindowRole::DockPreview == _role,
        ._TakesFocusOnShow = WindowRole::Normal == _role || WindowRole::Popup == _role
    }, _shareWindow);

    if(!_window)
    {
        std::println("Failed to create the window {}", _name);
        return;
    }

    if(!_shareWindow)
    {
        _shareWindow = _window;
        FontManager::SetUploadContext(_window);
    }

    //Lets a window bar, which only gets the surface, reach this one, e.g. to undock it
    _window->SetUserPointer(this);
    _window->SetDropCallback(&Window::dropCallback);

    _prevResizeX = (f64)_width;
    _prevResizeY = (f64)_height;

    Surface::MakeCurrent(_window);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f); //what is left where nothing draws, the corners outside the background: invisible
    i32
        framebufferWidth { _width },
        framebufferHeight { _height };
    _window->GetFramebufferSize(framebufferWidth, framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);

    static bool shadersInitialized = false;
    if (!shadersInitialized)
    {
        ShaderManager::Init();
        shadersInitialized = true;
    }

    _projection = std::make_unique<Projection>(static_cast<f32>(_width), static_cast<f32>(_height));
    _background.emplace(_projection.get(), BackgroundHooks { ._OnCornerRadiiChange = [this]() { takeCornerRadii(_backgroundCornerRadii, *_background); } });
    _border.emplace(_projection.get(), BorderHooks { ._OnWidthChange = {}, ._OnCornerRadiiChange = [this]() { takeCornerRadii(_borderCornerRadii, *_border); } });
    _shapeCut.emplace(_projection.get());
    _background->SetTransitionSettings(&_transitionSettings);
    _background->setStyleSource(&_flavorHashes, StylePart::Background);
    _background->SetPosition(glm::vec3((f32)_width * 0.5f, (f32)_height * 0.5f, -1.0f));
    _background->SetSize(glm::vec2((f32)_width, (f32)_height));
    _background->SetRotation(glm::vec3(0.0f));

    if(!_border)
        return;

    _border->SetTransitionSettings(&_transitionSettings);
    _border->setStyleSource(&_flavorHashes, StylePart::Border);
    _border->SetPosition(glm::vec3((f32)_width * 0.5f, (f32)_height * 0.5f, 0.0f));
    _border->SetSize(glm::vec2((f32)_width, (f32)_height));
    _border->SetRotation(glm::vec3(0.0f));
    //No frame until one is asked for, since a Frame starts with a 5 px border
    _border->SetBuiltInWidth(StyleKey {}, 0.0f);

    //Linked as a widget's are, so the frame's inward glow and the fill's glow over the frame draw around each other
    _background->_linkedBorder = &*_border;
    _border->_linkedBackground = &*_background;
    _background->SetBuiltInColors(StyleKey {}, std::array { glm::vec4(0.086f, 0.086f, 0.1137f, 1.0f) }, ColorState::Enabled);
}

std::vector<RetroFuturaGUI::Window*>& RetroFuturaGUI::Window::getAllWindows()
{
    //Deliberately never freed: a window owned by a static is destroyed after every other static, and still takes itself off
    static std::vector<Window*>* windows { new std::vector<Window*>() };
    return *windows;
}