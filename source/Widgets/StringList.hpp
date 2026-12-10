#pragma once
#include "config.hpp"
#include "IncludeHelper.hpp"
#include "IWidget.hpp"
#include "ItemTextStyle.hpp"
#include "Text.hpp"
#include <concepts>
#include <format>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief What a StringList item's format takes as arguments (primitives or a string)
    template<typename T>
    concept StringListArgument = NumericValueType<std::remove_cvref_t<T>> || std::convertible_to<const T&, std::string_view>;

    /// @brief Texts in rows and columns, all in one style. The rows share the list's height and the columns its width, so
    ///        every item has a cell of the same size. The markup lists the items (Items={ "South", "East" }), the code sets
    ///        them by position: list.SetItem(0, "Left stick X: {:+.3f}", x)
    class StringList final : public IWidget
    {
    public:
        /// @brief Which way the items fill the list
        enum class ItemFlow : u32
        {
            Down,
            Across
        };

        /// @brief Constructs an empty StringList under the given parent widget/window
        StringList(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        StringList() = delete;
        StringList(const StringList&) = delete;
        StringList(StringList&&) = delete;
        auto operator =(const StringList&) = delete;
        auto operator =(StringList&&) = delete;
        ~StringList() = default;

        /// @brief Draws the items
        void Draw() override;

        /// @brief Replaces the items with these texts, shown as they are. Braces in them are no format
        void SetItems(std::span<const std::string_view> items);

        /// @brief Sets an item's text from a format and its arguments, as std::format writes them:
        ///        SetItem(0, "Left stick X: {:+.3f}", x). Plain text is SetItem(0, "{}", text). Does nothing past the last item
        /// @bechaml internal
        template<StringListArgument... Args>
        void SetItem(const uSize index, std::format_string<Args...> format, Args&&... args)
        {
            setItemText(index, std::format(format, std::forward<Args>(args)...));
        }

        /// @brief Adds an item after the last one, its text from a format and its arguments as in SetItem
        /// @bechaml internal
        template<StringListArgument... Args>
        void AddItem(std::format_string<Args...> format, Args&&... args)
        {
            addItemText(std::format(format, std::forward<Args>(args)...));
        }

        /// @brief Removes an item; the ones after it move up a place. Does nothing past the last item
        void RemoveItem(const uSize index);

        /// @brief Removes every item
        void ClearItems();

        /// @brief Returns an item's text, empty past the last item
        std::string_view GetItem(const uSize index) const;

        /// @brief Returns how many items the list holds
        uSize GetItemCount() const;

        /// @brief Sets how many columns share the list's width, at least 1. 1 by default
        void SetColumns(const uSize columnCount);

        /// @brief Returns how many columns share the list's width
        uSize GetColumns() const;

        /// @brief Sets which way the items fill the list. Down by default
        void SetFlow(const ItemFlow flow);

        /// @brief Returns which way the items fill the list
        ItemFlow GetFlow() const;

        /// @brief Returns the style every item shows: its colors, font, alignment and padding
        ItemTextStyle& GetItemText();
        const ItemTextStyle& GetItemText() const;

    protected:
        void applySize(const glm::vec3& size) override;
        void applyPosition(const glm::vec3& position) override;

    private:
        void applyColors(const ColorState state) override;

        /// @brief Sets an item's text when the index is inside the list
        void setItemText(const uSize index, std::string text);

        /// @brief Adds an item and lays the items out again, since the rows change
        void addItemText(std::string text);

        /// @brief A new item showing the text in the font the item style shows
        std::unique_ptr<Text> createItem(std::string_view text);

        /// @brief Takes the font, alignment and padding the item style shows and lays the items out again
        void applyItemLayout(const ItemTextLayout& layout);

        /// @brief Gives a text the font the item style shows, when a family is known
        void applyFont(Text& text) const;

        /// @brief Places every item in its cell: the rows share the height, the columns the width
        void placeItems();

        /// @brief How many rows the items take in the columns
        uSize getRowCount() const;

        ItemTextStyle _itemText;
        std::vector<std::unique_ptr<Text>> _items {};
        uSize _columnCount { 1 };
        ItemFlow _flow { ItemFlow::Down };
        ColorState _shownState { ColorState::Enabled }; //Enabled or Disabled: a list can't be hovered, clicked or selected

    //Style
        std::string _fontFamily {};
        f32
            _fontSize { FontManager::ToPixels(11.0f, FontSizeUnit::Points) },
            _padding { 4.0f };
        PlatformBridge::Fonts::Slant _slant { PlatformBridge::Fonts::Slant::Roman };
        PlatformBridge::Fonts::Weight _fontWeight { PlatformBridge::Fonts::Weight::Normal };
        TextAlignment _alignment { TextAlignment::Left };
    };
}