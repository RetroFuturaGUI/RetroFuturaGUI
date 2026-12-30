#pragma once
#include "IWidget.hpp"
#include "IContainer.hpp"
#include "IPrefabCode.hpp"
#include "Signal.hpp"
#include <string_view>
#include "IncludeHelper.hpp"
#include "Lasagna.hpp"
#include <memory>
#include <string>
#include <utility>
#include <print>

namespace RetroFuturaGUI
{
    /// @brief A group of widgets in a root container of its own, which builds, owns and parents them. The root container is
    ///        a Lasagna unless SetRootContainer gives it another one
    class Prefab final : public IWidget, public IContainer
    {
    public:
        /// @brief Constructs a prefab and a Lasagna as its root container, its fallback until SetRootContainer replaces it.
        /// @param axisDefinition The rows, columns and layers of the prefab's Lasagna. Falls back to a single full-size cell if invalid
        Prefab(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow, const AxisDefinition& axisDefinition = SingleCellAxis);
        Prefab() = delete;
        Prefab(const Prefab&) = delete;
        Prefab(Prefab&&) = delete;
        ~Prefab() override = default;
        auto operator =(const Prefab&) = delete;
        auto operator =(Prefab&&) = delete;
        void Draw() override;

        /// @brief Builds the prefab's root container, any container, in place of the one it has, which is destroyed with its
        ///        widgets. It takes the prefab's size and position, and the prefab is its parent
        /// @param containerName The root container's name, which its children's paths go through
        /// @param args Constructor arguments after the parent window, such as a Lasagna's AxisDefinition
        /// @return The new root container
        /// @warning Call while building the prefab, before its widgets are added and before it draws
        /// @bechaml internal
        template<RootContainer T, typename... Args>
        T* SetRootContainer(std::string_view containerName, Args&&... args)
        {
            std::unique_ptr<T> container { std::make_unique<T>(containerName, _rootProjection, this, WidgetTypeID::Prefab, _parentWindow, std::forward<Args>(args)...) };
            T* root { container.get() };
            adoptRootContainer(std::move(container));
            return root;
        }

        /// @brief Returns the root container.
        IWidget* GetRootContainer() const;

        /// @brief Returns the root container as T, or nullptr when it is of another kind.
        template<RootContainer T>
        T* GetRootContainer() const
        {
            return dynamic_cast<T*>(_rootContainer.get());
        }

        /// @brief Takes the prefab's own code, which its widgets' signals call, in place of any before. It is destroyed before
        ///        the widgets, as the prefab goes
        /// @bechaml internal
        void AdoptCode(std::unique_ptr<IPrefabCode> code);

        /// @brief Returns the prefab's own code as T, or nullptr when it has none or of another kind.
        template<std::derived_from<IPrefabCode> T>
        T* GetCode() const
        {
            return dynamic_cast<T*>(_code.get());
        }

    //A Lasagna root's tracks and cells. Without a Lasagna root these change nothing. Reach the root through GetRootContainer
        /// @brief Replaces the rows, columns and layers of the prefab's Lasagna, keeping every child in its cell and span. A child
        ///        reaching past the new last track is removed, destroyed at the start of the next Interact. An invalid definition
        ///        changes nothing
        /// @return The names of the children removed
        std::vector<std::string> SetAxisDefinition(const AxisDefinition& axisDefinition);

        /// @brief Returns the rows, columns and layers of the prefab's Lasagna, a single cell without one
        const AxisDefinition& GetAxisDefinition() const;

        /// @brief Replaces the column tracks, as SetAxisDefinition does with the rows and layers kept
        /// @return The names of the children removed.
        std::vector<std::string> SetColumnDefinition(std::vector<f32> columnDefinition);

        /// @brief Replaces the row tracks, as SetAxisDefinition does with the columns and layers kept
        /// @return The names of the children removed.
        std::vector<std::string> SetRowDefinition(std::vector<f32> rowDefinition);

        /// @brief Replaces the layer tracks, as SetAxisDefinition does with the rows and columns kept
        /// @return The names of the children removed
        std::vector<std::string> SetLayerDefinition(std::vector<f32> layerDefinition);

        void ShowChildWidget(std::string_view name, const bool show);
        bool IsChildWidgetShown(std::string_view name) const;

        /// @brief Returns the child of the prefab's Lasagna with the given name, or nullptr when there is none, it isn't of type T
        ///        or the root container isn't a Lasagna.
        template<WidgetTypes T> T* GetChildWidget(std::string_view name) const
        {
            Lasagna* lasagna { getLasagna() };

            if(!lasagna)
                return nullptr;

            return lasagna->GetWidget<T>(name);
        }

        /// @brief Builds a widget of type T in the prefab's Lasagna, which owns it and is its parent.
        /// @param args Extra constructor arguments
        /// @return The attached widget, or nullptr if the root container isn't a Lasagna, the name is already taken, or the target
        ///         cell is out of range or occupied
        template<WidgetTypes T, typename... Args>
        T* AddWidget(std::string_view name, const CellPlacement& placement, Args&&... args)
        {
            Lasagna* lasagna { getLasagna() };

            if(!lasagna)
            {
                std::println("ERROR::PREFAB::ROOT_IS_NO_LASAGNA::{}::{}", _name, name);
                return nullptr;
            }

            return lasagna->AddWidget<T>(name, placement, std::forward<Args>(args)...);
        }

        /// @brief Removes the child with the given name. It is destroyed at the start of the next Interact, so its own slot may remove it.
        /// @return false when no child has that name, or the root container isn't a Lasagna
        bool RemoveChildWidget(std::string_view name);

        /// @brief Connects a slot that runs once a frame, before the prefab's widgets update. A prefab's code follows what
        ///        changes by itself through it (OnUpdate=Slots.X in the prefab's markup), such as a playback that ended
        void Connect_OnUpdate(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnUpdate slot
        void Disconnect_OnUpdate(const typename Signal<>::Slot& slot);

    protected:
        void applySize(const Vector3& size) override;

        void applyPosition(const Vector3& position) override;

    private:
        void interact() override;

        /// @brief The first widget inside it to be selected, for a Carousel it is on
        IWidget* findSelectableChild() override;

        /// @brief Passes the frame's update on to every widget, hidden ones included.
        void update() override;

        /// @brief Takes the root container in place of the one before, laid out at the prefab's size and position
        void adoptRootContainer(std::unique_ptr<IWidget> container);

        /// @brief Returns the root container while it is a Lasagna, else nullptr
        Lasagna* getLasagna() const;

        Projection* _rootProjection { nullptr }; //the projection the root container draws with, as the prefab was given it
        std::unique_ptr<IWidget> _rootContainer { nullptr };
        std::unique_ptr<IPrefabCode> _code { nullptr }; //after the root container, so it goes before the widgets it reaches
        Signal<>
            _onUpdate,
            _onUpdateAsync;
    };
}