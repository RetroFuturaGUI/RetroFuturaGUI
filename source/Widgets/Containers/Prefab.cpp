#include "Prefab.hpp"
#include "Surface.hpp"
#include "IWidget.hpp"
#include "IncludeHelper.hpp"
#include "Transition.hpp"
#include "config.hpp"
#include <memory>
#include <print>

RetroFuturaGUI::Prefab::Prefab(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow, const AxisDefinition& axisDefinition)
    : RetroFuturaGUI::IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow), _rootProjection(projection)
{
    //Without this the prefab stays WidgetTypeID::None and the dynamic library dispatch never matches it
    _widgetTypeID = WidgetTypeID::Prefab;

    const bool axisDefinitionIsValid { axisDefinition.IsValid() };

    if(!axisDefinitionIsValid)
        std::println("ERROR::PREFAB::INVALID_AXIS_DEFINITION::{}::falling back to a single cell", name);

    //The fallback root container, named after the prefab so their Lasagnas stay tellable apart in debug output
    const std::string lasagnaName { std::string(name) + "_Lasagna" };
    _rootContainer = std::make_unique<Lasagna>(lasagnaName, projection, this, WidgetTypeID::Prefab, parentWindow,
                                               axisDefinitionIsValid ? axisDefinition : SingleCellAxis);

    //Lasagna sizes itself to the whole projection in its constructor. Adopt that so GetSize()/GetPosition()
    //on the prefab report what it actually draws, until a parent Lasagna places it.
    _size = _rootContainer->GetSize();
    _position = _rootContainer->GetPosition();
}

void RetroFuturaGUI::Prefab::Draw()
{
    if(!_rootContainer)
        return;

    _rootContainer->DrawAtOpacity();
}

void RetroFuturaGUI::Prefab::interact()
{
    if(!_rootContainer)
        return;

    _rootContainer->Interact();
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::Prefab::findSelectableChild()
{
    return findSelectableIn(_rootContainer.get());
}

void RetroFuturaGUI::Prefab::update()
{
    _onUpdate.Emit();
    _onUpdateAsync.EmitAsync();

    if(!_rootContainer)
        return;

    _rootContainer->Update();
}

void RetroFuturaGUI::Prefab::Connect_OnUpdate(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onUpdateAsync.Connect(slot);
    else
        _onUpdate.Connect(slot);
}

void RetroFuturaGUI::Prefab::Disconnect_OnUpdate(const typename Signal<>::Slot& slot)
{
    _onUpdate.Disconnect(slot);
    _onUpdateAsync.Disconnect(slot);
}

void RetroFuturaGUI::Prefab::applySize(const Vector3& size)
{
    if(!_rootContainer)
        return;

    //The base call keeps _size in step - without it GetSize() on a prefab stays at its constructed value forever
    IWidget::applySize(size);

    _rootContainer->SetSize(size);
}

void RetroFuturaGUI::Prefab::applyPosition(const Vector3& position)
{
    if(!_rootContainer)
        return;

    IWidget::applyPosition(position);

    _rootContainer->SetPosition(position);
}

void RetroFuturaGUI::Prefab::adoptRootContainer(std::unique_ptr<IWidget> container)
{
    const Transitions::InstantScope instant { true }; //the root container follows the prefab, which its parent lays out, at once
    _rootContainer = std::move(container);

    if(!_rootContainer)
        return;

    _rootContainer->SetPosition(_position);
    _rootContainer->SetSize(_size);
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::Prefab::GetRootContainer() const
{
    return _rootContainer.get();
}

RetroFuturaGUI::Lasagna* RetroFuturaGUI::Prefab::getLasagna() const
{
    return dynamic_cast<Lasagna*>(_rootContainer.get());
}

std::vector<std::string> RetroFuturaGUI::Prefab::SetAxisDefinition(const AxisDefinition& axisDefinition)
{
    Lasagna* lasagna { getLasagna() };

    if(!lasagna)
        return {};

    return lasagna->SetAxisDefinition(axisDefinition);
}

const RetroFuturaGUI::AxisDefinition& RetroFuturaGUI::Prefab::GetAxisDefinition() const
{
    const Lasagna* lasagna { getLasagna() };

    if(!lasagna)
        return SingleCellAxis;

    return lasagna->GetAxisDefinition();
}

std::vector<std::string> RetroFuturaGUI::Prefab::SetColumnDefinition(std::vector<f32> columnDefinition)
{
    Lasagna* lasagna { getLasagna() };

    if(!lasagna)
        return {};

    return lasagna->SetColumnDefinition(std::move(columnDefinition));
}

std::vector<std::string> RetroFuturaGUI::Prefab::SetRowDefinition(std::vector<f32> rowDefinition)
{
    Lasagna* lasagna { getLasagna() };

    if(!lasagna)
        return {};

    return lasagna->SetRowDefinition(std::move(rowDefinition));
}

std::vector<std::string> RetroFuturaGUI::Prefab::SetLayerDefinition(std::vector<f32> layerDefinition)
{
    Lasagna* lasagna { getLasagna() };

    if(!lasagna)
        return {};

    return lasagna->SetLayerDefinition(std::move(layerDefinition));
}

void RetroFuturaGUI::Prefab::ShowChildWidget(std::string_view name, const bool show)
{
    Lasagna* lasagna { getLasagna() };

    if(!lasagna)
        return;

    lasagna->ShowWidget(name, show);
}

bool RetroFuturaGUI::Prefab::IsChildWidgetShown(std::string_view name) const
{
    const Lasagna* lasagna { getLasagna() };

    if(!lasagna)
        return false;

    return lasagna->IsWidgetShown(name);
}

bool RetroFuturaGUI::Prefab::RemoveChildWidget(std::string_view name)
{
    Lasagna* lasagna { getLasagna() };

    if(!lasagna)
        return false;

    return lasagna->RemoveWidget(name);
}
void RetroFuturaGUI::Prefab::AdoptCode(std::unique_ptr<IPrefabCode> code)
{
    _code = std::move(code);
}