#include "Window.hpp"
#include "Scene.hpp"
#include "IDropDown.hpp"
#include "ContextMenu.hpp"
#include "Tooltip.hpp"
#include <algorithm>
#include <array>
#include <span>

i32 RetroFuturaGUI::Window::GetBackgroundImageId() const
{
    if(!_background)
        return -1;

    const u32 textureID { _background->GetImageTextureID() };
    if(0 == textureID)
        return -1;

    return static_cast<i32>(textureID);
}

RetroFuturaGUI::Background& RetroFuturaGUI::Window::GetBackground()
{
    return *_background;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::Window::GetBackground() const
{
    return *_background;
}

void RetroFuturaGUI::Window::SetLasagna(Lasagna* lasagna)
{
    _lasagna = lasagna;
    UpdateLayout();
}

RetroFuturaGUI::Lasagna* RetroFuturaGUI::Window::GetLasagna() const
{
    return _lasagna;
}

void RetroFuturaGUI::Window::AddScene(Scene* scene)
{
    InsertScene(scene, _scenes.size());
}

void RetroFuturaGUI::Window::InsertScene(Scene* scene, const uSize index)
{
    if(!scene)
        return;

    if(std::find(_scenes.begin(), _scenes.end(), scene) != _scenes.end())
        return;

    _scenes.insert(std::next(_scenes.begin(), static_cast<i64>(std::min(index, _scenes.size()))), scene);
    UpdateLayout();
    scene->emitLoad();

    //A scene that changes nothing about the title still hears it once, so its title bar starts with it
    if(!followSceneTitles())
        scene->emitTitleChange(_shownTitle);
}

void RetroFuturaGUI::Window::RemoveScene(Scene* scene)
{
    if(!scene)
        return;

    const std::vector<Scene*>::iterator found { std::find(_scenes.begin(), _scenes.end(), scene) };

    if(found == _scenes.end())
        return;

    _scenes.erase(found);
    UpdateLayout();
    scene->emitUnload();
    followSceneTitles();
}

void RetroFuturaGUI::Window::UpdateLayout()
{
    const Transitions::InstantScope instant { true }; //the window lays its scenes out at once, whatever transitions their widgets have
    ScreenRect client { ._Origin = glm::vec2(0.0f), ._Extent = glm::vec2((f32)_width, (f32)_height) };

    const f32
        glowMargin { getFrameGlowMargin() },
        frameWidth { getLaidOutFrameWidth() };
    _laidOutFrame = glm::vec2(glowMargin, frameWidth);
    placeParts(glowMargin);

    glm::vec2 backgroundShrink { 0.0f };

    //Inside the frame's glow, the frame and the gap to it, unless the window fills the screen and has neither. A tab shows no frame either
    if(!fillsScreen() && !IsInTab())
    {
        const glm::vec2 limit { client._Extent * 0.5f };
        const glm::vec2 shrink { (glm::min)(glm::vec2(glowMargin + frameWidth + _borderGap), limit) };
        client._Origin += shrink;
        client._Extent -= shrink * 2.0f;
        backgroundShrink = 0.0f < _borderGap ? shrink : (glm::min)(glm::vec2(glowMargin), limit); //without a gap the fill reaches under the frame
    }

    insetBackground(backgroundShrink);

    //Docked scenes take their strip in the order they were added, so the first one to claim an edge also owns the corner where two claims meet.
    //A scene hidden in a tab reserves nothing while the window is in one.
    for(Scene* scene : _scenes)
    {
        if(!isSceneShown(scene) || !scene->HasReservedEdge())
            continue;

        const ScreenRect strip { reserveEdge(scene->GetReservedEdge(), scene->GetReservedThickness(), client) };

        scene->SetPosition(glm::vec3(strip.GetCenter(), scene->GetPosition().z));
        scene->SetSize(glm::vec3(strip._Extent, scene->GetSize().z));
    }

    _clientRect = client;

    //Overlay scenes and the root Lasagna share whatever the docked scenes left.
    for(Scene* scene : _scenes)
    {
        if(!scene || scene->HasReservedEdge())
            continue;

        scene->SetPosition(glm::vec3(client.GetCenter(), scene->GetPosition().z));
        scene->SetSize(glm::vec3(client._Extent, scene->GetSize().z));
    }

    if(!_lasagna)
        return;

    _lasagna->SetPosition(glm::vec3(client.GetCenter(), _lasagna->GetPosition().z));
    _lasagna->SetSize(glm::vec3(client._Extent, _projection->GetDepth())); //the depth its layers spread over, flat under perspective.
}

void RetroFuturaGUI::Window::SetPerspective(const f32 viewingDistance)
{
    if(!_projection)
        return;

    _projection->SetPerspective(viewingDistance, std::nullopt, std::nullopt);
    UpdateLayout();
}

void RetroFuturaGUI::Window::SetOrthographic()
{
    if(!_projection)
        return;

    _projection->SetOrthographic();
    UpdateLayout();
}

const RetroFuturaGUI::ScreenRect& RetroFuturaGUI::Window::GetClientRect() const
{
    return _clientRect;
}

void RetroFuturaGUI::Window::SetTransition(const TransitionProperty properties, const Transition& transition)
{
    Transitions::Override(_ownTransitions, properties, transition);
    StylingManager::ResolveTransitions(_ownTransitions, _flavorHashes, _transitionSettings);
}

void RetroFuturaGUI::Window::ResetTransition(const TransitionProperty properties)
{
    Transitions::Reset(_ownTransitions, properties);
    StylingManager::ResolveTransitions(_ownTransitions, _flavorHashes, _transitionSettings);
}

RetroFuturaGUI::Transition RetroFuturaGUI::Window::GetTransition(const TransitionProperty property) const
{
    return Transitions::Resolve(_transitionSettings, property);
}

glm::vec4 RetroFuturaGUI::Window::GetDrawnCornerRadii() const
{
    return drawnCornerRadii(_backgroundCornerRadii);
}

RetroFuturaGUI::CutShape RetroFuturaGUI::Window::GetBackgroundShape() const
{
    return getBackgroundCutShape();
}

glm::vec4 RetroFuturaGUI::Window::drawnCornerRadii(const glm::vec4& asked) const
{
    //The whole screen (Android) has the device's corners, none of its own
    if(fillsScreen())
        return glm::vec4(0.0f);

    if(IsInTab())
        return _tabCornerRadii;

    glm::vec4 radii { asked };

    if(!_noCornerRadiiWhenDocked)
        return radii;

    const glm::bvec4 squared { getSquaredCorners() };

    for(glm::length_t corner = 0; 4 > corner; ++corner)
    {
        if(squared[corner])
            radii[corner] = 0.0f;
    }

    return radii;
}

RetroFuturaGUI::ScreenRect RetroFuturaGUI::Window::reserveEdge(const DockEdge edge, const f32 thickness, ScreenRect& client)
{
    const bool horizontal { edge == DockEdge::Left || edge == DockEdge::Right };
    const f32 taken { std::clamp(thickness, 0.0f, horizontal ? client._Extent.x : client._Extent.y) };

    ScreenRect strip { ._Origin = client._Origin, ._Extent = client._Extent };

    switch(edge)
    {
    case DockEdge::Top:
        strip._Origin.y = client._Origin.y + client._Extent.y - taken;
        strip._Extent.y = taken;
        client._Extent.y -= taken;
    break;
    case DockEdge::Bottom:
        strip._Extent.y = taken;
        client._Origin.y += taken;
        client._Extent.y -= taken;
    break;
    case DockEdge::Left:
        strip._Extent.x = taken;
        client._Origin.x += taken;
        client._Extent.x -= taken;
    break;
    case DockEdge::Right:
        strip._Origin.x = client._Origin.x + client._Extent.x - taken;
        strip._Extent.x = taken;
        client._Extent.x -= taken;
    break;
    }

    return strip;
}

void RetroFuturaGUI::Window::updateProjection()
{
    updateSize();

    if(!_window)
        return;

    //The layout is in its own pixels, GL draws into the framebuffer's, more of them on a dense screen (Surface::GetContentScale)
    i32
        framebufferWidth { _width },
        framebufferHeight { _height };
    _window->GetFramebufferSize(framebufferWidth, framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
}

bool RetroFuturaGUI::Window::updateSize()
{
    if(!_window)
        return false;

    if(!_projection)
        return false;

    _window->GetSize(_width, _height);

    if (_lastSize == glm::ivec2(_width, _height))
    {
        //The frame's width or its glow changed, through a setter or the flavors, so the content moves in or out with them
        if(isFrameLayoutStale())
            UpdateLayout();

        return false;
    }

    _projection->UpdateProjectionMatrix((f32)_width, (f32)_height);
    UpdateLayout(); //sizes the background and the frame to the window too
    _lastSize = { _width, _height };
    _windowSizeChanged = false;
    return true;
}

void RetroFuturaGUI::Window::placeParts(const f32 glowMargin)
{
    if(!_background)
        return;

    if(!_border)
        return;

    const glm::vec2 windowSize { (f32)_width, (f32)_height };
    _background->SetSize(windowSize);
    _background->SetPosition(glm::vec3(windowSize * 0.5f, -1.0f));

    //The frame keeps its width and moves in by the glow's, so the glow around it stays inside the window
    _border->SetSize((glm::max)(windowSize - glm::vec2(glowMargin * 2.0f), glm::vec2(0.0f)));
    _border->SetPosition(glm::vec3(windowSize * 0.5f, 0.0f));

    //The glow shines from the frame's inner edge into the gap too, as around a widget's border
    _border->_hasBackgroundGap = 0.0f < _borderGap && 0.0f < getLaidOutFrameWidth();
}

f32 RetroFuturaGUI::Window::getLaidOutFrameWidth() const
{
    if(!_border)
        return 0.0f;

    if(fillsScreen() || !isFrameDrawn())
        return 0.0f;

    return _border->GetWidth();
}

f32 RetroFuturaGUI::Window::getFrameGlowMargin() const
{
    if(!_border)
        return 0.0f;

    if(0.0f == getLaidOutFrameWidth())
        return 0.0f; //no frame, no glow

    const Glow& glow { _border->GetGlow() };

    if(!glow.IsShown())
        return 0.0f;

    return (std::max)(0.0f, glow.GetWidth());
}

bool RetroFuturaGUI::Window::isFrameLayoutStale() const
{
    return glm::vec2(getFrameGlowMargin(), getLaidOutFrameWidth()) != _laidOutFrame;
}

void RetroFuturaGUI::Window::drawContent()
{
    applyCornerRadii();
    _background->Draw();
    drawLasagna();

    for(Scene* scene : _scenes)
    {
        if(!isSceneShown(scene))
            continue;

        //Each scene starts with a fresh depth buffer, so a scene added later always draws over the ones loaded before
        Shader::ClearDepth();

        //Cut to its area, so what reaches past it (a widget with a negative padding) never covers a neighbouring scene
        const glm::vec3
            position { scene->GetPosition() },
            size { scene->GetSize() };
        const Shader::ClipScope clip { glm::vec4(position.x - size.x * 0.5f, position.y - size.y * 0.5f, size.x, size.y), position.z, *_projection };
        scene->Draw();
    }

    IDropDown::DrawShown(); //after every scene, so an open list covers the widgets drawn after its box
    cutToBackground();
    drawFrame();

    const bool
        isContextMenuDrawn { ContextMenu::DrawShown(_window) },
        isTooltipDrawn { Tooltip::DrawShown(_window) }; //last, so it covers every scene

    //Only then, since each cut fades the fill's smoothed edge once more
    if(isContextMenuDrawn || isTooltipDrawn)
        cutToOutline();
}

void RetroFuturaGUI::Window::SetBorderGap(const f32 gap)
{
    _borderGap = (std::max)(0.0f, gap);
    UpdateLayout();
}

f32 RetroFuturaGUI::Window::GetBorderGap() const
{
    return _borderGap;
}

void RetroFuturaGUI::Window::insetBackground(const glm::vec2& shrink)
{
    if(!_background)
        return;

    //Top, right, bottom, left. The window cuts itself to the fill (getBackgroundCutShape), so the gap is cut away with it
    _background->setInset(glm::vec4(shrink.y, shrink.x, shrink.y, shrink.x));
}

void RetroFuturaGUI::Window::drawFrame()
{
    if(!_border)
        return;

    if(!isFrameDrawn())
        return;

    //A fresh depth buffer, so the frame lies over every scene
    Shader::ClearDepth();
    _border->Draw();
}

bool RetroFuturaGUI::Window::isFrameDrawn() const
{
    if(!_border)
        return false;

    if(IsInTab())
        return false; //it would cut the selected field off from the content

    //Width 0, the default, means no frame
    return 0.0f < _border->GetWidth();
}

void RetroFuturaGUI::Window::cutToBackground()
{
    const std::array shapes { getBackgroundCutShape() };
    cutToShapes(shapes);
    drawGapGlow();
}

void RetroFuturaGUI::Window::drawGapGlow()
{
    if(!_border)
        return;

    if(!_background)
        return;

    if(!_background->_backgroundPlane)
        return;

    if(!_border->_borderFrame)
        return;

    if(!_border->_hasBackgroundGap || !_border->GetGlow().IsShown())
        return;

    //The cut took the frame's inward glow out of the gap along with what the scenes drew there. Drawn again where the
    //fill left no mark in the stencil, it shows in the gap only, as the background left it. At the frame's own depth, so
    //under the window's perspective its edge lands on the frame's. One drawn deeper would come out smaller
    Plane& fill { *_background->_backgroundPlane };
    std::array<GLboolean, 4> colorMask { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };
    glGetBooleanv(GL_COLOR_WRITEMASK, colorMask.data());

    glEnable(GL_STENCIL_TEST);
    glStencilMask(0xFF);
    glClear(GL_STENCIL_BUFFER_BIT);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    Shader::ClearDepth();
    fill.Draw(); //marks the fill alone
    glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);

    glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    Shader::ClearDepth(); //the fill's depth would hide the glow, which lies in front of it now
    _border->drawInwardGlow(_border->_borderFrame->GetPosition().z - Border::_glowDepthOffset); //where the frame draws its outward one
    glDisable(GL_STENCIL_TEST);
}

void RetroFuturaGUI::Window::cutToOutline()
{
    if(!isFrameDrawn())
    {
        cutToBackground();
        return;
    }

    //The frame's shape grown by its glow, which lies around it
    const f32 glowMargin { getFrameGlowMargin() };
    CutShape outline { getFrameCutShape() };
    outline._Size += glm::vec2(glowMargin * 2.0f);
    outline._CornerRadii += glm::vec4(glowMargin);

    const std::array shapes { getBackgroundCutShape(), outline };
    cutToShapes(shapes);
}

void RetroFuturaGUI::Window::cutToShapes(std::span<const CutShape> shapes)
{
    if(!_shapeCut)
        return;

    if(IsInTab())
        return;

    const glm::vec2 windowSize { (f32)_width, (f32)_height };

    //A docked or maximized window's square corners leave nothing to erase.
    for(const CutShape& shape : shapes)
    {
        const glm::vec2 halfSize { shape._Size * 0.5f };
        const bool coversWindow
        {
            glm::all(glm::lessThanEqual(shape._Center - halfSize, glm::vec2(0.0f)))
            && glm::all(glm::greaterThanEqual(shape._Center + halfSize, windowSize))
        };

        if(coversWindow && glm::vec4(0.0f) == shape._CornerRadii)
            return;
    }

    _shapeCut->SetSize(windowSize);
    _shapeCut->SetPosition(glm::vec3(windowSize * 0.5f, 0.0f));
    _shapeCut->SetShapes(shapes);
    _shapeCut->Draw();
}

RetroFuturaGUI::CutShape RetroFuturaGUI::Window::getBackgroundCutShape() const
{
    const glm::vec2 windowSize { (f32)_width, (f32)_height };
    const CutShape wholeWindow { ._Center = windowSize * 0.5f, ._Size = windowSize, ._CornerRadii = glm::vec4(0.0f), ._CutCorners = CutCorners::None };

    if(!_background)
        return wholeWindow;

    if(!_background->_backgroundPlane)
        return wholeWindow;

    const Plane& fill { *_background->_backgroundPlane };
    return CutShape { ._Center = glm::vec2(fill.GetPosition()), ._Size = fill.GetSize(), ._CornerRadii = fill.GetShownCornerRadii(), ._CutCorners = fill.GetCutCorners() };
}

RetroFuturaGUI::CutShape RetroFuturaGUI::Window::getFrameCutShape() const
{
    const glm::vec2 windowSize { (f32)_width, (f32)_height };
    const CutShape wholeWindow { ._Center = windowSize * 0.5f, ._Size = windowSize, ._CornerRadii = glm::vec4(0.0f), ._CutCorners = CutCorners::None };

    if(!_border)
        return wholeWindow;

    if(!_border->_borderFrame)
        return wholeWindow;

    const Frame& frame { *_border->_borderFrame };
    return CutShape { ._Center = glm::vec2(frame.GetPosition()), ._Size = frame.GetSize(), ._CornerRadii = frame.GetShownCornerRadii(), ._CutCorners = frame.GetCutCorners() };
}

void RetroFuturaGUI::Window::drawLasagna()
{
    if(!_lasagna)
        return;

    _lasagna->DrawAtOpacity();
}

void RetroFuturaGUI::Window::updateLasagna()
{
    if(!_lasagna)
        return;

    _lasagna->Update();
}

void RetroFuturaGUI::Window::applyCornerRadii()
{
    const glm::vec4
        backgroundRadii { drawnCornerRadii(_backgroundCornerRadii) },
        borderRadii { drawnCornerRadii(_borderCornerRadii) };

    if(backgroundRadii == _appliedBackgroundCornerRadii && borderRadii == _appliedBorderCornerRadii)
        return;

    _appliedBackgroundCornerRadii = backgroundRadii;
    _appliedBorderCornerRadii = borderRadii;

    if(_background)
        _background->setDrawnCornerRadii(backgroundRadii);

    if(_border)
       _border->setDrawnCornerRadii(borderRadii);
}

void RetroFuturaGUI::Window::takeCornerRadii(glm::vec4& asked, const IWidgetDecoration& part)
{
    asked = part.GetCornerRadii();
    _appliedBackgroundCornerRadii = glm::vec4(-1.0f); //the drawn radii are handed over again at the next draw
}

bool RetroFuturaGUI::Window::isSceneShown(const Scene* scene) const
{
    if(!scene)
        return false;

    if(!scene->IsActive())
        return false;

    if(!IsInTab())
        return true;

    return scene->IsShownInTab();
}

RetroFuturaGUI::Border& RetroFuturaGUI::Window::GetBorder()
{
    return *_border;
}

const RetroFuturaGUI::Border& RetroFuturaGUI::Window::GetBorder() const
{
    return *_border;
}

void RetroFuturaGUI::Window::AddFlavor(std::string_view name)
{
    if(HasFlavor(name))
        return;

    _flavorNames.emplace_back(name);
    StylingManager::composeFlavorHashes(_styleScope, StylingManager::GetAestheticHash(_aesthetic), WidgetTypeID::Window, StyleAccessor::None, _flavorNames, _flavorHashes);
    restyleParts();
}

void RetroFuturaGUI::Window::RemoveFlavor(std::string_view name)
{
    const u32 removedHash { StylingManager::GetFlavorHash(name) };
    const auto found { std::ranges::find_if(_flavorNames, [removedHash](const std::string& flavor) { return StylingManager::GetFlavorHash(flavor) == removedHash; }) };

    if(_flavorNames.end() == found)
        return;

    _flavorNames.erase(found);
    StylingManager::composeFlavorHashes(_styleScope, StylingManager::GetAestheticHash(_aesthetic), WidgetTypeID::Window, StyleAccessor::None, _flavorNames, _flavorHashes);
    restyleParts();
}

bool RetroFuturaGUI::Window::HasFlavor(std::string_view name) const
{
    const u32 hash { StylingManager::GetFlavorHash(name) };
    return std::ranges::any_of(_flavorNames, [hash](const std::string& flavor) { return StylingManager::GetFlavorHash(flavor) == hash; });
}

void RetroFuturaGUI::Window::setStyleScope(const StyleScope scope)
{
    if(scope == _styleScope)
        return;

    _styleScope = scope;
    StylingManager::composeFlavorHashes(_styleScope, StylingManager::GetAestheticHash(_aesthetic), WidgetTypeID::Window, StyleAccessor::None, _flavorNames, _flavorHashes);
    restyleParts();
}

const std::vector<std::string>& RetroFuturaGUI::Window::GetFlavors() const
{
    return _flavorNames;
}

void RetroFuturaGUI::Window::SetAesthetic(std::string_view name)
{
    if(name == _aesthetic)
        return;

    _aesthetic = name;
    StylingManager::composeFlavorHashes(_styleScope, StylingManager::GetAestheticHash(_aesthetic), WidgetTypeID::Window, StyleAccessor::None, _flavorNames, _flavorHashes);
    restyleParts();
    StylingManager::markChanged();
}

const std::string& RetroFuturaGUI::Window::GetAesthetic() const
{
    return _aesthetic;
}

void RetroFuturaGUI::Window::restyleParts()
{
    _styleGeneration = StylingManager::GetGeneration();
    StylingManager::ResolveTransitions(_ownTransitions, _flavorHashes, _transitionSettings);

    if(_background)
        static_cast<IWidgetDecoration&>(*_background).restyle(); //through the base, which lets the window in.

    if(_border)
        static_cast<IWidgetDecoration&>(*_border).restyle();
}

void RetroFuturaGUI::Window::followFlavors()
{
    if(StylingManager::GetGeneration() == _styleGeneration)
        return;

    _styleGeneration = StylingManager::GetGeneration();
    StylingManager::ResolveTransitions(_ownTransitions, _flavorHashes, _transitionSettings);
}

bool RetroFuturaGUI::Window::fillsScreen() const
{
    if(!_window)
        return false;

    return _window->FillsScreen();
}