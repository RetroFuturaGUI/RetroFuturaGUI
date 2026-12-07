#pragma once
#include "IncludeHelper.hpp"
#include "HoverText.hpp"
#include "IWidget.hpp"
#include "Text.hpp"
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    class GraphHolder;

    /// @brief The base of the graphs a GraphHolder holds (Line3dGraph, Surface3dGraph, Label3dGraph)
    class I3dGraph : public IWidget
    {
    public:
        I3dGraph(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        I3dGraph() = delete;
        I3dGraph(const I3dGraph&) = delete;
        I3dGraph(I3dGraph&&) = delete;
        ~I3dGraph() override = default;
        auto operator =(const I3dGraph&) = delete;
        auto operator =(I3dGraph&&) = delete;

        /// @brief Sets the label of the set index, such as a line's name. It may be set before the set is bound
        void SetLabel(const uSize index, std::string_view labelText);

        /// @brief Returns the label of the set index, empty for a set without one
        std::string_view GetLabel(const uSize index) const;

        /// @brief Sets the font of the labels and of the text next to the pointer. Text draws nothing until it has a font
        void SetLabelFontFamily(std::string_view fontFamily, const f32 fontSize, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight fontWeight);

        /// @brief Returns the label font family, empty until set
        const std::string& GetLabelFontFamily() const;

        /// @brief Returns the label font slant
        PlatformBridge::Fonts::Slant GetLabelFontSlant() const;

        /// @brief Returns the label font weight
        PlatformBridge::Fonts::Weight GetLabelFontWeight() const;

        /// @brief Returns the label font size in the given unit
        f32 GetLabelFontSize(const FontSizeUnit sizeUnit) const;

        /// @brief Returns the text next to the pointer and the box behind it
        HoverText& GetHoverText();

        /// @brief Returns the text next to the pointer and the box behind it
        const HoverText& GetHoverText() const;

    protected:
        /// @brief The holder the graph draws in, nullptr outside one
        GraphHolder* getHolder() const;

        /// @brief A point of the data, in the holder's axes' values, in the box's untilted layout. Unchanged outside a holder
        glm::vec3 valueToLayout(const glm::vec3& value) const;

        /// @brief Whether a point of the box's untilted layout lies inside the holder's box, where the holder doesn't cut it
        ///        away. Always inside outside a holder
        bool isInsideBox(const glm::vec3& layoutPoint) const;

        /// @brief The middle of the holder's box, in the axes' values. What a Pulse scales around and a Displacement moves
        ///        away from. 0 outside a holder
        glm::vec3 getAxesMiddle() const;

        /// @brief A point of the layout, through the frame the graph last drew or took the pointer in, as the projection gets it
        glm::vec3 toDrawn(const glm::vec3& layoutPoint) const;

        /// @brief A point as the projection gets it, on the window, in pixels from its bottom left. Nothing behind the eye
        std::optional<glm::vec2> drawnToWindow(const glm::vec3& drawnPoint) const;

        /// @brief How many window pixels one pixel upright on the screen spans at a point as the projection gets it: less further
        ///        away under perspective
        f32 getWindowScale(const glm::vec3& drawnPoint) const;

        /// @brief Creates labels until there are count of them
        void growLabelsTo(const uSize count);

        /// @brief Has text take the label font (SetLabelFontFamily), now and whenever it changes. The text must live as long as
        ///        the graph, as a part of it does
        void useLabelFont(Text& text);

        /// @brief Draws text upright on the screen, its center at a point as the projection gets it, in its own colors
        void drawUpright(Text& text, const glm::vec3& drawnCenter);

        /// @brief Draws the text next to the pointer on its box, beside the anchor (as the projection gets it), gap pixels away.
        ///        In lineColors where the hover text takes its line's color
        void drawHoverText(const std::string& string, const glm::vec3& drawnAnchor, const f32 gap, std::span<const glm::vec4> lineColors);

        /// @brief Text clips its glyphs to a box around its position: for a label floating over the box, a box that just holds it
        static void fitClipBox(Text& text);

        static constexpr f32
            _labelGap = 4.0f,
            _hoverTextPadding = 3.0f;

    private:
        /// @brief Gives text the label font and lays its content out again in it. Nothing until SetLabelFontFamily
        void applyLabelFont(Text* text) const;

        std::vector<std::string> _labels {};
        HoverText _hoverText { &_projection };
        std::vector<Text*> _labelFontTexts {};
        std::string _labelFontFamily {};
        f32 _labelFontSize { FontManager::ToPixels(16.0f, FontSizeUnit::Points) };
        PlatformBridge::Fonts::Slant _labelFontSlant { PlatformBridge::Fonts::Slant::Roman };
        PlatformBridge::Fonts::Weight _labelFontWeight { PlatformBridge::Fonts::Weight::Normal };
    };
}