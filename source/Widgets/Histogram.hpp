#pragma once
#include "IncludeHelper.hpp"
#include "config.hpp"
#include "IRangedMultiValue.hpp"

namespace RetroFuturaGUI
{
    class Histogram final : public IRangedMultiValue
    {
    public:
        /// @brief Constructs a Histogram widget with non-owning data. Data must be updated externally, and must remain valid for the lifetime of the Histogram or be set to nullptr.
        Histogram(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        Histogram() = delete;
        Histogram(const Histogram&) = delete;
        Histogram(Histogram&&) = delete;
        ~Histogram() = default;
        auto operator =(const Histogram&) = delete;
        auto operator =(Histogram&&) = delete;

        void Draw() override;
        void SetBarInterstice(const f32 interstice);

        /// @brief Returns the gap between neighboring bars, in pixels
        f32 GetBarInterstice() const;

        template<NumericValueType T> bool SetData(std::span<const T> data, const bool emitSignal)
        {
            return IRangedMultiValue::SetData<T>(0, data, emitSignal);
        }

    private:
        void calculateBarWidth();
        f32 calculateBarHeight(const uSize index) const;

        /// @brief Fits the plot between the axes, then the bars into it
        void alignElementsToTrack() override;
        void drawGraph() override;
        glm::vec3 calculateBarPosition(const uSize index) const;
        glm::vec3 calculateBarRotation() const;
        void interact() override;

        /// @brief One number per bar.
        uSize getIndexCount() const override;

        /// @brief The middle of the bar at index, across the data area's width
        f32 getIndexFraction(const uSize index) const override;

        /// @brief A vertical Histogram lies along the widget's y-axis, its bars growing along x, so x and y swap
        glm::vec2 plotToWorldOffset(const glm::vec2& plotPoint) const override;

        /// @brief The width of a bar over a row length wide, with no gap before the first or after the last
        f32 barWidthFor(const f32 length) const;

        f32
            _barWidth { 20.0f },
            _barInterstice { 3.0f };
    };
}