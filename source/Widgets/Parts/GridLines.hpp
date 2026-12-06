#pragma once
#include "IncludeHelper.hpp"
#include "ShaderLayers.hpp"
#include "StyledPart.hpp"
#include <span>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief The lines a graph draws along the rows and columns of its grid, such as a surface's mesh. Hidden by default. The
    ///        graph owns it and hands it out through GetGridLines(), so it is styled as surface.GetGridLines().SetColors(...)
    class GridLines final : public IStyledPart
    {
    public:
        GridLines() = default;
        GridLines(const GridLines&) = delete;
        GridLines(GridLines&&) = delete;
        ~GridLines() = default;
        auto operator =(const GridLines&) = delete;
        auto operator =(GridLines&&) = delete;

        /// @brief Shows or hides the lines. Hidden by default
        /// @bechaml setter
        /// @bechaml name Shown
        void Show(const bool show);

        /// @brief Returns whether the lines are shown.
        bool IsShown() const;

        /// @brief Sets the lines' color, over every flavor: the first of the colors shows. None leave it to the widget's flavors
        ///        and the built-in one
        void SetColors(std::span<const glm::vec4> colors);

        /// @brief Returns the colors set on the lines themselves, empty when unset
        const std::vector<glm::vec4>& GetColors() const;

        /// @brief Returns the colors that show: the lines' own, else their widget's flavors', else the built-in ones
        const std::vector<glm::vec4>& GetShownColors() const;

        /// @brief Sets how wide the lines are, in screen pixels however far away they lie, over every flavor
        void SetWidth(const f32 width);

        /// @brief Returns how wide the lines are, in screen pixels: their own width, a flavor's, or the built-in one
        f32 GetWidth() const;

        /// @brief Leaves a setting to the widget's flavors and the built-in look (colors: set none instead)
        void ResetSetting(const StyleSetting setting);

    //Called by the widget that owns the part, which alone holds a StyleKey
        /// @brief Sets the built-in color(s). The widget type's own look, which everything else overrides
        void SetBuiltInColors(const StyleKey& key, std::span<const glm::vec4> colors);

        /// @brief Sets the built-in width, in screen pixels.
        void SetBuiltInWidth(const StyleKey& key, const f32 width);

    private:
        /// @brief Takes the width through the layers again
        void restyle() override;

        static constexpr f32 _defaultWidth { 1.0f };

        LayeredColors _colors {}; //its colors are its Enabled ones
        LayeredSetting<f32> _widthLayer {};
        bool _isShown { false };
    };
}