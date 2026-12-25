#ifdef RETROFUTURAGUI_MODULES
module;
#include "ModuleExternals.hpp"
module RetroFuturaGUI;
#else
#include "StylingManager.hpp"
#include <format>
#endif

RetroFuturaGUI::FlavorScope::FlavorScope(const StyleScope scope, const u32 aestheticHash)
    : _scope(scope), _aestheticHash(aestheticHash)
{
}

RetroFuturaGUI::Flavor& RetroFuturaGUI::FlavorScope::GetEntry(const WidgetTypeID widgetType, const StyleAccessor accessor) const
{
    return StylingManager::GetFlavor(StylingManager::getScopeEntryName(_scope, _aestheticHash, widgetType, accessor));
}

bool RetroFuturaGUI::FlavorScope::HasEntry(const WidgetTypeID widgetType, const StyleAccessor accessor) const
{
    return StylingManager::HasFlavor(StylingManager::getScopeEntryName(_scope, _aestheticHash, widgetType, accessor));
}

void RetroFuturaGUI::FlavorScope::RemoveEntry(const WidgetTypeID widgetType, const StyleAccessor accessor) const
{
    StylingManager::RemoveFlavor(StylingManager::getScopeEntryName(_scope, _aestheticHash, widgetType, accessor));
}

RetroFuturaGUI::Flavor& RetroFuturaGUI::FlavorScope::GetTitle() const
{
    return GetEntry(WidgetTypeID::Label, StyleAccessor::Title);
}

RetroFuturaGUI::Flavor& RetroFuturaGUI::FlavorScope::GetIcon() const
{
    return GetEntry(WidgetTypeID::Button, StyleAccessor::Icon);
}

RetroFuturaGUI::FlavorScope RetroFuturaGUI::StylingManager::GetScope(const StyleScope scope)
{
    return FlavorScope(scope, 0);
}

RetroFuturaGUI::Flavor& RetroFuturaGUI::FlavorScope::GetAnyWidget() const
{
    return GetEntry(WidgetTypeID::None);
}

RetroFuturaGUI::FlavorScope RetroFuturaGUI::StylingManager::GetAesthetic(std::string_view name, const StyleScope scope)
{
    return FlavorScope(scope, GetAestheticHash(name));
}

u32 RetroFuturaGUI::StylingManager::GetAestheticHash(std::string_view name)
{
    return name.empty() ? 0 : Fnv1aHash(name);
}

std::string RetroFuturaGUI::StylingManager::getScopeEntryName(const StyleScope scope, const u32 aestheticHash, const WidgetTypeID widgetType, const StyleAccessor accessor)
{
    //Angle brackets, as no flavor name an application gives has them.
    if(0 == aestheticHash)
        return std::format("<{}>{}:{}", static_cast<u32>(scope), static_cast<i32>(widgetType), static_cast<u32>(accessor));

    return std::format("<{}:{}>{}:{}", aestheticHash, static_cast<u32>(scope), static_cast<i32>(widgetType), static_cast<u32>(accessor));
}

void RetroFuturaGUI::StylingManager::composeFlavorHashes(const StyleScope scope, const u32 aestheticHash, const WidgetTypeID widgetType, const StyleAccessor accessors, std::span<const std::string> ownFlavors, std::vector<u32>& hashes)
{
    hashes.clear();

    //Each scope's accessor entries come before its plain one.
    const auto addScope = [&hashes, widgetType, accessors](const StyleScope added, const u32 aesthetic)
    {
        for(const StyleAccessor accessor : { StyleAccessor::On, StyleAccessor::Icon, StyleAccessor::Title })
        {
            if(HasStyleAccessor(accessors, accessor))
                hashes.push_back(GetFlavorHash(getScopeEntryName(added, aesthetic, widgetType, accessor)));
        }

        hashes.push_back(GetFlavorHash(getScopeEntryName(added, aesthetic, widgetType, StyleAccessor::None)));
        hashes.push_back(GetFlavorHash(getScopeEntryName(added, aesthetic, WidgetTypeID::None, StyleAccessor::None))); //its <AnyWidget>, after the type's entries
    };

    //Inside a popup: its type's scope before the shared one, the Aesthetic's entries before the library's each time
    const auto addPopupScope = [&addScope, aestheticHash](const StyleScope added)
    {
        if(0 != aestheticHash)
            addScope(added, aestheticHash);

        addScope(added, 0);
    };

    if(StyleScope::None != scope && StyleScope::Popup != scope)
        addPopupScope(scope);

    if(StyleScope::None != scope)
        addPopupScope(StyleScope::Popup);

    for(const std::string& name : ownFlavors)
        hashes.push_back(GetFlavorHash(name));

    //The Aesthetic's entries by type come after the widget's own flavors, before .default
    if(0 != aestheticHash)
        addScope(StyleScope::None, aestheticHash);
}

RetroFuturaGUI::Flavor& RetroFuturaGUI::StylingManager::GetFlavor(std::string_view name)
{
    std::unique_ptr<Flavor>& flavor { _flavors[GetFlavorHash(name)] };

    if(!flavor)
    {
        flavor = std::make_unique<Flavor>();
        markChanged(); //widgets that named it before it existed take it now
    }

    return *flavor;
}

RetroFuturaGUI::Flavor& RetroFuturaGUI::StylingManager::GetDefaultFlavor()
{
    return GetFlavor("default");
}

bool RetroFuturaGUI::StylingManager::HasFlavor(std::string_view name)
{
    return _flavors.contains(GetFlavorHash(name));
}

void RetroFuturaGUI::StylingManager::RemoveFlavor(std::string_view name)
{
    const u32 flavorHash { GetFlavorHash(name) };

    if(GetFlavorHash("default") == flavorHash)
        return;

    if(0 == _flavors.erase(flavorHash))
        return;

    markChanged();
}

u32 RetroFuturaGUI::StylingManager::GetFlavorHash(std::string_view name)
{
    if(!name.empty() && '.' == name.front())
        name.remove_prefix(1);

    return Fnv1aHash(name);
}

u32 RetroFuturaGUI::StylingManager::GetGeneration()
{
    return _generation;
}

const std::vector<RetroFuturaGUI::Vector4>* RetroFuturaGUI::StylingManager::FindColors(std::span<const u32> flavorHashes, const StylePart part, const ColorState state)
{
    return FindFirst<const std::vector<Vector4>*>(flavorHashes, part, [state](const FlavorPart& style) -> const std::vector<Vector4>*
    {
        const std::vector<Vector4>& colors { style.GetColors(state) };
        return colors.empty() ? nullptr : &colors;
    });
}

std::optional<RetroFuturaGUI::Vector4> RetroFuturaGUI::StylingManager::FindCornerRadii(std::span<const u32> flavorHashes, const StylePart part)
{
    return FindFirst<std::optional<Vector4>>(flavorHashes, part, [](const FlavorPart& style) { return style.GetCornerRadii(); });
}

std::optional<RetroFuturaGUI::CutCorners> RetroFuturaGUI::StylingManager::FindCutCorners(std::span<const u32> flavorHashes, const StylePart part)
{
    return FindFirst<std::optional<CutCorners>>(flavorHashes, part, [](const FlavorPart& style) { return style.GetCutCorners(); });
}

std::optional<f32> RetroFuturaGUI::StylingManager::FindSkew(std::span<const u32> flavorHashes, const StylePart part)
{
    return FindFirst<std::optional<f32>>(flavorHashes, part, [](const FlavorPart& style) { return style.GetSkew(); });
}

std::optional<f32> RetroFuturaGUI::StylingManager::FindRasterAnimationSpeed(std::span<const u32> flavorHashes, const StylePart part, const ColorState state)
{
    return FindFirst<std::optional<f32>>(flavorHashes, part, [state](const FlavorPart& style) { return style.GetRasterAnimationSpeed(state); });
}

std::optional<f32> RetroFuturaGUI::StylingManager::FindWidth(std::span<const u32> flavorHashes, const StylePart part)
{
    return FindFirst<std::optional<f32>>(flavorHashes, part, [](const FlavorPart& style) { return style.GetWidth(); });
}

void RetroFuturaGUI::StylingManager::ResolveTransitions(const TransitionSettings& own, std::span<const u32> flavorHashes, TransitionSettings& shown)
{
    for(const TransitionProperty property : Transitions::AllProperties)
    {
        const std::optional<Transition>& ownTransition { Transitions::GetOverride(own, property) };
        const std::optional<Transition> transition { ownTransition ? ownTransition : FindFirst<std::optional<Transition>>(flavorHashes, [property](const Flavor& flavor) -> const std::optional<Transition>& { return Transitions::GetOverride(flavor.GetTransitions(), property); }) };

        if(transition)
            Transitions::Override(shown, property, *transition);
        else
            Transitions::Reset(shown, property);
    }
}

std::vector<RetroFuturaGUI::Motion> RetroFuturaGUI::StylingManager::CollectMotions(std::span<const u32> flavorHashes)
{
    std::vector<Motion> motions {};
    const u32 defaultHash { GetFlavorHash("default") };

    const auto collect = [&motions](const Flavor& flavor)
    {
        for(const Motion& motion : flavor.GetMotions())
            motions.push_back(motion); //Motions keeps the first of the same kind, axis and state
    };

    for(uSize index { 0 }; flavorHashes.size() >= index; ++index)
    {
        const Flavor* flavor { findFlavor(flavorHashes.size() > index ? flavorHashes[index] : defaultHash) }; //.default last.

        if(!flavor)
            continue; //not made, or removed

        collect(*flavor);

        for(const u32 borrowedHash : flavor->_flavorHashes)
        {
            const Flavor* borrowed { findFlavor(borrowedHash) };

            if(!borrowed)
                continue; //not made, or removed

            collect(*borrowed);
        }
    }

    return motions;
}

void RetroFuturaGUI::StylingManager::markChanged()
{
    ++_generation;
}

const RetroFuturaGUI::Flavor* RetroFuturaGUI::StylingManager::findFlavor(const u32 flavorHash)
{
    const auto found { _flavors.find(flavorHash) };
    return _flavors.end() == found ? nullptr : found->second.get();
}