#pragma once
#include "IncludeHelper.hpp"
#include "Environment.hpp"
#include "IContainer.hpp"
#include "IWidget.hpp"
#include <concepts>
#include <memory>
#include <print>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief Groups widgets inside an Environment, so they move, turn and scale as one
    class Node final : public IWidget, public IContainer
    {
    public:
        Node(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        Node() = delete;
        Node(const Node&) = delete;
        Node(Node&&) = delete;
        ~Node() override = default;
        auto operator =(const Node&) = delete;
        auto operator =(Node&&) = delete;

        /// @brief Builds a widget of type T in the Node and owns it. The Node passes its Environment's projection and its window
        ///        on to it. Widgets draw in the order they were attached
        /// @param args Constructor arguments after the parent window, such as an Image's path.
        /// @return The new widget, or nullptr, building nothing, when the name is taken. The widget lives until it is removed
        ///         or the Node is destroyed.
        /// @warning Call from the GUI thread only: a widget creates OpenGL objects, and those must stay on the context's thread.
        template<std::derived_from<IWidget> T, typename... Args>
        T* AddWidget(std::string_view name, const EnvironmentPlacement& placement, Args&&... args)
        {
            if(findEntry(name))
            {
                std::println("ERROR::NODE::WIDGET_NAME_TAKEN::{}::{}", _name, name);
                return nullptr;
            }

            std::unique_ptr<T> widget { std::make_unique<T>(name, &_projection, this, _widgetTypeID, _parentWindow, std::forward<Args>(args)...) };
            T* attachedWidget { widget.get() };
            _entries.push_back(EnvironmentEntry { ._Widget = std::move(widget), ._Placement = placement, ._Show = true });
            placeWidget(_entries.back());
            return attachedWidget;
        }

        /// @brief Removes the widget with the given name
        bool RemoveWidget(std::string_view name);

        /// @brief Returns the widget with the given name, or nullptr when there is none or it isn't a T
        template<std::derived_from<IWidget> T> T* GetWidget(std::string_view name) const
        {
            const EnvironmentEntry* entry { findEntry(name) };

            if(!entry)
                return nullptr;

            return dynamic_cast<T*>(entry->_Widget.get());
        }

        /// @brief Returns the widget with the given name, or nullptr when there is none
        IWidget* GetWidget(std::string_view name) const;

        /// @brief Returns the widget attached at the index, in attachment order, or nullptr past the last one
        IWidget* GetWidget(const uSize index) const;

        /// @brief Returns how many widgets the Node holds
        uSize GetWidgetCount() const;

        /// @brief Moves the widget with the given name within the Node
        /// @return false when no widget has that name
        bool SetPlacement(std::string_view name, const EnvironmentPlacement& placement);

        /// @brief Returns where the widget with the given name sits in the Node, or nullptr when there is none
        const EnvironmentPlacement* GetPlacement(std::string_view name) const;

        /// @brief Sets whether the widget with the given name is drawn. A hidden widget keeps its placement
        void ShowWidget(std::string_view name, const bool show);

        /// @brief Returns whether the widget with the given name is drawn. false when there is none
        bool IsWidgetShown(std::string_view name) const;

        /// @brief Draws every shown widget in attachment order
        void Draw() override;

    protected:
        /// @brief Sets the Node's size in window pixels. Its Environment's units times its size factor. Places the widgets anew
        void applySize(const Vector3& size) override;

        /// @brief Sets the window position of the Node's center, moving the widgets along
        void applyPosition(const Vector3& position) override;

    private:
        /// @brief Sweeps the removed widgets, then passes the frame's input on to the shown ones in attachment order
        void interact() override;

        /// @brief The first widget inside it to be selected for a Carousel it is on
        IWidget* findSelectableChild() override;

        /// @brief Places the widgets whose motions move them, then passes the frame's update on to every widget, hidden ones included
        void update() override;

        EnvironmentEntry* findEntry(std::string_view name);
        const EnvironmentEntry* findEntry(std::string_view name) const;

        /// @brief Places the widget untilted in window pixels, from the Node's position. The Node's frame turns it with the Node
        void placeWidget(const EnvironmentEntry& entry) const;

        /// @brief The placement a widget is turned toward what it looks at with its motions on top. depth stops a
        ///        ring of widgets looking at each other
        EnvironmentPlacement getShownPlacement(const EnvironmentEntry& entry, const uSize depth = 0) const;

        /// @brief The direction from where the widget shows (in units), toward what it looks at in the Node's untilted pixels.
        ///        Zero while there is nothing to look at
        Vector3 getLookDirection(const EnvironmentEntry& entry, const Vector3& position, const uSize depth) const;

        std::vector<EnvironmentEntry> _entries {};
        std::vector<std::unique_ptr<IWidget>> _removedWidgets {}; //destroyed at the start of the next Interact
    };
}