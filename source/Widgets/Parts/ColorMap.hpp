#pragma once
#include "IncludeHelper.hpp"
#include "StyledPart.hpp"
#include <span>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief The colors a graph gives its values, from the lowest value's to the highest's, blended evenly between them. The
    ///        graph owns it and hands it out through GetColorMap(), so it is styled as surface.GetColorMap().SetColors(...)
    class ColorMap final : public IStyledPart
    {
    public:
        ColorMap() = default;
        ColorMap(const ColorMap&) = delete;
        ColorMap(ColorMap&&) = delete;
        ~ColorMap() = default;
        auto operator =(const ColorMap&) = delete;
        auto operator =(ColorMap&&) = delete;

        /// @brief Sets the colors, from the lowest value's to the highest's, over every flavor. None leave them to the widget's
        ///        flavors and the built-in ones
        void SetColors(std::span<const glm::vec4> colors);

        /// @brief Returns the colors set on the map itself, empty when unset
        const std::vector<glm::vec4>& GetColors() const;

        /// @brief Returns the colors that show: the map's own, else its widget's flavors', else the built-in ones
        const std::vector<glm::vec4>& GetShownColors() const;

    //Called by the widget that owns the part, which alone holds a StyleKey
        /// @brief Sets the built-in colors. The widget type's own look, which everything else overrides
        void SetBuiltInColors(const StyleKey& key, std::span<const glm::vec4> colors);

    private:
        /// @brief Nothing to hand on: the colors are taken through the layers whenever they are read
        void restyle() override;

        LayeredColors _colors {}; //its colors are its Enabled ones
    };
}