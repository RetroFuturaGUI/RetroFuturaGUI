#pragma once
#include "IWidget.hpp"
#include "IncludeHelper.hpp"
#include "Plane.hpp"
#include <memory>
#include <vector>
#include "Border.hpp"
#include "config.hpp"

namespace RetroFuturaGUI
{
    class ColorPreview final : public IWidget
    {
    public:
        enum class DualPreviewAlignment : u32
        {
            Horizontal,
            Vertical
        };

        ColorPreview() = delete;
        ColorPreview(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        ~ColorPreview() = default;
        ColorPreview(const ColorPreview&) = delete;
        ColorPreview(ColorPreview&&) = delete;
        auto operator =(const ColorPreview&) = delete;
        auto operator =(ColorPreview&&) = delete;
        
        /// @brief Returns the color currently being previewed.
        const glm::vec4& GetColor() const;

        /// @brief Sets the color to preview. Its alpha lets the checkerboard behind it show through.
        void SetPreviewColor(const glm::vec4& color);

        void Draw() override;

        /// @brief Enables the dual preview (off by default). One half shows the color over the checkerboard, the other the same
        /// color fully opaque, so its transparency and its plain hue read side by side
        void EnableDualPreview(const bool enable);

        /// @brief Returns whether the dual preview is on
        bool IsDualPreviewEnabled() const;

        /// @brief Sets which way the dual preview is split: Horizontal puts the halves side by side, Vertical stacks them.
        void SetDualPreviewAlignment(const DualPreviewAlignment alignment);

        /// @brief Returns which way the dual preview is split
        DualPreviewAlignment GetDualPreviewAlignment() const;

        /// @brief Returns the ColorPreviews's border
        Border& GetBorder();

        /// @brief Returns the ColorPreviews's border
        const Border& GetBorder() const;

    protected:
        /// @brief Sets the size of the whole widget. While the dual preview is on, its two halves split it
        void applySize(const glm::vec3& size) override;

        /// @brief Sets the world position, stacking the previewed colors and the border in front of the checkerboard
        void applyPosition(const glm::vec3& position) override;

    private:
        /// @brief Sizes and places the checkerboard, both previewed colors and the border for the current split
        void alignColorPreview();

        inline static constexpr const glm::vec4
            _primaryCheckeredColor { 1.0f, 1.0f, 1.0f, 1.0f },
            _secondaryCheckeredColor { 0.8f, 0.8f, 0.8f, 1.0f };
        glm::vec4
            _previewColor { 1.0f },
            _opaquePreviewColor { 1.0f };
        std::unique_ptr<Plane>
            _checkeredBackground { nullptr },
            _colorRect { nullptr },
            _opaqueColorRect { nullptr };
        Border _border { &_projection };
        DualPreviewAlignment _previewAlignment { DualPreviewAlignment::Horizontal };
        bool _isDualPreviewEnabled { false };

        /// @brief The fill the checkerboard's squares are drawn over. A Plane draws nothing at all until it holds a color.
        std::vector<glm::vec4> _checkeredFillColor { _primaryCheckeredColor };

        /// @brief Side length of every checkerboard square, in pixels. A Plane keeps a span over this, so it has to outlive the call.
        std::vector<f32> _checkeredSquareWidth { 8.0f };
    };
}