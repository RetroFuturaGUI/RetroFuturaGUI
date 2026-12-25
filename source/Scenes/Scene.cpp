#include "Scene.hpp"
#include "Surface.hpp"
#include "IHierarchyNode.hpp"
#include "IncludeHelper.hpp"
#include "Projection.hpp"
#include "Window.hpp"
#include "SceneLoader.hpp"
#include "Shader.hpp"
#include <memory>
#include <utility>

RetroFuturaGUI::Scene::Scene(std::string_view name, Window* parentWindow)
    : _name(name), _parentWindow(parentWindow)
{

}

void RetroFuturaGUI::Scene::Interact()
{
    if(!_active)
        return;

    if(!_rootContainer)
        return;

    const SceneLoader::AssetScope assets { *this }; //what loads while the scene runs counts as its own
    _onInteract.Emit();
    _onInteractAsync.EmitAsync();

    _rootContainer->Interact();
}

void RetroFuturaGUI::Scene::Update()
{
    if(!_active)
        return;

    if(!_rootContainer)
        return;

    const SceneLoader::AssetScope assets { *this };
    _onUpdate.Emit();
    _onUpdateAsync.EmitAsync();
#if RETROFUTURAGUI_FISHTANK_VR
    updateFishtankVR();
#endif

    _rootContainer->Update();
}

void RetroFuturaGUI::Scene::Draw()
{
    if(!_active)
        return;

    if(!_rootContainer)
        return;

    const SceneLoader::AssetScope assets { *this }; //a flavor's image loads while drawing
    drawBackground();
    _rootContainer->DrawAtOpacity();
}

void RetroFuturaGUI::Scene::Connect_OnInteract(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onInteractAsync.Connect(slot);
    else
        _onInteract.Connect(slot);
}

void RetroFuturaGUI::Scene::Disconnect_OnInteract(const typename Signal<>::Slot& slot)
{
    _onInteract.Disconnect(slot);
    _onInteractAsync.Disconnect(slot);
}

void RetroFuturaGUI::Scene::Connect_OnUpdate(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onUpdateAsync.Connect(slot);
    else
        _onUpdate.Connect(slot);
}

void RetroFuturaGUI::Scene::Disconnect_OnUpdate(const typename Signal<>::Slot& slot)
{
    _onUpdate.Disconnect(slot);
    _onUpdateAsync.Disconnect(slot);
}

void RetroFuturaGUI::Scene::SetActive(const bool active)
{
    if(_active == active)
        return;

    _active = active;
    requestWindowLayout();

    if(_active)
    {
        _onActivateAsync.EmitAsync();
        _onActivate.Emit();
        return;
    }

    _onDeactivateAsync.EmitAsync();
    _onDeactivate.Emit();
}

bool RetroFuturaGUI::Scene::IsActive() const
{
    return _active;
}

void RetroFuturaGUI::Scene::SetEnabled(const bool enable, const bool emitSignal)
{
    _isEnabled = enable;
    _isEnabledSignalEmitted = emitSignal;
}

bool RetroFuturaGUI::Scene::IsEnabled() const
{
    return _isEnabled;
}

bool RetroFuturaGUI::Scene::IsEnabledSignalEmitted() const
{
    return _isEnabledSignalEmitted;
}

void RetroFuturaGUI::Scene::Connect_OnLoad(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onLoadAsync.Connect(slot);
    else
        _onLoad.Connect(slot);
}

void RetroFuturaGUI::Scene::Disconnect_OnLoad(const typename Signal<>::Slot& slot)
{
    _onLoad.Disconnect(slot);
    _onLoadAsync.Disconnect(slot);
}

void RetroFuturaGUI::Scene::Connect_OnUnload(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onUnloadAsync.Connect(slot);
    else
        _onUnload.Connect(slot);
}

void RetroFuturaGUI::Scene::Disconnect_OnUnload(const typename Signal<>::Slot& slot)
{
    _onUnload.Disconnect(slot);
    _onUnloadAsync.Disconnect(slot);
}

void RetroFuturaGUI::Scene::Connect_OnActivate(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onActivateAsync.Connect(slot);
    else
        _onActivate.Connect(slot);
}

void RetroFuturaGUI::Scene::Disconnect_OnActivate(const typename Signal<>::Slot& slot)
{
    _onActivate.Disconnect(slot);
    _onActivateAsync.Disconnect(slot);
}

void RetroFuturaGUI::Scene::Connect_OnDeactivate(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onDeactivateAsync.Connect(slot);
    else
        _onDeactivate.Connect(slot);
}

void RetroFuturaGUI::Scene::Disconnect_OnDeactivate(const typename Signal<>::Slot& slot)
{
    _onDeactivate.Disconnect(slot);
    _onDeactivateAsync.Disconnect(slot);
}

void RetroFuturaGUI::Scene::emitLoad()
{
    _onLoadAsync.EmitAsync();
    _onLoad.Emit();
}

void RetroFuturaGUI::Scene::emitUnload()
{
    _onUnloadAsync.EmitAsync();
    _onUnload.Emit();
}

void RetroFuturaGUI::Scene::SetTitle(std::string_view title)
{
    if(title == _title)
        return;

    _title = title;
    requestWindowTitle();
}

const std::string& RetroFuturaGUI::Scene::GetTitle() const
{
    return _title;
}

void RetroFuturaGUI::Scene::Connect_OnTitleChange(const typename Signal<std::string>::Slot& slot, const bool async)
{
    if(async)
        _onTitleChangeAsync.Connect(slot);
    else
        _onTitleChange.Connect(slot);
}

void RetroFuturaGUI::Scene::Disconnect_OnTitleChange(const typename Signal<std::string>::Slot& slot)
{
    _onTitleChange.Disconnect(slot);
    _onTitleChangeAsync.Disconnect(slot);
}

void RetroFuturaGUI::Scene::emitTitleChange(const std::string& title)
{
    _onTitleChangeAsync.EmitAsync(title);
    _onTitleChange.Emit(title);
}

void RetroFuturaGUI::Scene::ShowInTab(const bool show)
{
    if(_shownInTab == show)
        return;

    _shownInTab = show;
    requestWindowLayout();
}

bool RetroFuturaGUI::Scene::IsShownInTab() const
{
    return _shownInTab;
}

void RetroFuturaGUI::Scene::SetAesthetic(std::string_view name)
{
    _aesthetic = name; //the widgets follow on their next Update (IWidget::followStyleScope)
}

const std::string& RetroFuturaGUI::Scene::GetAesthetic() const
{
    return _aesthetic;
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::Scene::GetRootContainer() const
{
    return _rootContainer.get();
}

const std::string& RetroFuturaGUI::Scene::GetName() const
{
    return _name;
}

const RetroFuturaGUI::IHierarchyNode* RetroFuturaGUI::Scene::GetParent() const
{
    return _parentWindow;
}

std::vector<std::string> RetroFuturaGUI::Scene::SetLasagnaAxis(const AxisDefinition& axisDefinition, Projection* projection)
{
    Lasagna* lasagna { GetRootContainer<Lasagna>() };

    if(lasagna)
        return lasagna->SetAxisDefinition(axisDefinition);

    SetRootContainer<Lasagna>(projection, axisDefinition);
    return {};
}

void RetroFuturaGUI::Scene::SetSize(const Vector3& size)
{
    const Transitions::InstantScope instant { true }; //the root container follows the scene, which the window lays out, at once
    _size = size;
    placeBackground();

    if(!_rootContainer)
        return;

    _rootContainer->SetSize(_size);
}

const RetroFuturaGUI::Vector3& RetroFuturaGUI::Scene::GetSize() const
{
    return _size;
}

void RetroFuturaGUI::Scene::SetPosition(const Vector3& position)
{
    const Transitions::InstantScope instant { true }; //the root container follows the scene, which the window lays out, at once
    _position = position;
    placeBackground();

    if(!_rootContainer)
        return;

    _rootContainer->SetPosition(_position);
}

const RetroFuturaGUI::Vector3& RetroFuturaGUI::Scene::GetPosition() const
{
    return _position;
}

void RetroFuturaGUI::Scene::SetRotation(const Vector3& rotation)
{
    const Transitions::InstantScope instant { true }; //the root container follows the scene, which the window lays out, at once
    _rotation = rotation;

    if(!_rootContainer)
        return;

    _rootContainer->SetRotation(_rotation);
}

const RetroFuturaGUI::Vector3& RetroFuturaGUI::Scene::GetRotation() const
{
    return _rotation;
}

void RetroFuturaGUI::Scene::SetReservedEdge(const DockEdge edge, const f32 thickness)
{
    const f32 clampedThickness { 0.0f > thickness ? 0.0f : thickness };

    if(_hasReservedEdge && _reservedEdge == edge && _reservedThickness == clampedThickness)
        return;

    _hasReservedEdge = true;
    _reservedEdge = edge;
    _reservedThickness = clampedThickness;

    requestWindowLayout();
}

void RetroFuturaGUI::Scene::ClearReservedEdge()
{
    if(!_hasReservedEdge)
        return;

    _hasReservedEdge = false;
    _reservedThickness = 0.0f;

    requestWindowLayout();
}

bool RetroFuturaGUI::Scene::HasReservedEdge() const
{
    return _hasReservedEdge;
}

RetroFuturaGUI::DockEdge RetroFuturaGUI::Scene::GetReservedEdge() const
{
    return _reservedEdge;
}

f32 RetroFuturaGUI::Scene::GetReservedThickness() const
{
    return _reservedThickness;
}

void RetroFuturaGUI::Scene::requestWindowLayout() const
{
    if(!_parentWindow)
        return;

    _parentWindow->UpdateLayout();
}

void RetroFuturaGUI::Scene::requestWindowTitle() const
{
    if(!_parentWindow)
        return;

    _parentWindow->followSceneTitles();
}

RetroFuturaGUI::Surface* RetroFuturaGUI::Scene::getParentGlfwWindow() const
{
    if(!_parentWindow)
        return nullptr;

    return _parentWindow->GetSurface();
}

RetroFuturaGUI::Background& RetroFuturaGUI::Scene::GetBackground()
{
    if(!_background)
    {
        _background.emplace(getParentProjection());
        placeBackground();
    }

    return *_background;
}

#if RETROFUTURAGUI_FISHTANK_VR
RetroFuturaGUI::FishtankVR& RetroFuturaGUI::Scene::GetFishtankVR()
{
    if(!_fishtankVR)
        _fishtankVR.emplace(FishtankVR(*this, _parentWindow));

    return *_fishtankVR;
}
#endif

const RetroFuturaGUI::Screen* RetroFuturaGUI::Scene::GetScreen() const
{
    if(!_parentWindow)
        return nullptr;

    return _parentWindow->GetScreen();
}

#if RETROFUTURAGUI_FISHTANK_VR
void RetroFuturaGUI::Scene::updateFishtankVR()
{
    if(!_fishtankVR)
        return;

    _fishtankVR->update();
}
#endif

RetroFuturaGUI::Projection* RetroFuturaGUI::Scene::getParentProjection() const
{
    if(!_parentWindow)
        return nullptr;

    return _parentWindow->GetProjection();
}

void RetroFuturaGUI::Scene::placeBackground()
{
    if(!_background)
        return;

    _background->SetSize(_size.GetXY());
    _background->SetPosition(_position);
}

void RetroFuturaGUI::Scene::drawBackground()
{
    if(!_background)
        return;

    if(!_rootContainer)
        return;

    const Shader::OpacityScope opacity { _rootContainer->GetOpacity() };
    _background->Draw();
    Shader::ClearDepth(); //its widgets start on their own depth buffer, so none tilted back is hidden behind it
}

void RetroFuturaGUI::Scene::adoptRootContainer(std::unique_ptr<IWidget> container)
{
    const Transitions::InstantScope instant { true }; //the root container follows the scene, which the window lays out, at once
    _rootContainer = std::move(container);

    if(!_rootContainer)
        return;

    if(_size == Vector3(0.0f))
        return;

    _rootContainer->SetPosition(_position);
    _rootContainer->SetSize(_size);
    _rootContainer->SetRotation(_rotation);
}