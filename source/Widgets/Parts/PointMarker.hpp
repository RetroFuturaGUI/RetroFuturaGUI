#pragma once
#include "IncludeHelper.hpp"
#include "IWidgetDecoration.hpp"
#include "Plane.hpp"
#include <memory>
#include <span>

namespace RetroFuturaGUI
{
    /// @brief The shape a LineDiagram marks its data points with. A triangle is named by where its tip points
    enum class PointMarkerShape : u32
    {
        Cross,
        Circle,
        Square,
        Diamond,
        TriangleLeft,
        TriangleRight,
        TriangleUp,
        TriangleDown
    };

    /// @brief The mark a LineDiagram draws on every data point while its graph mask holds LineGraphMask::Scatter, in its
    ///        line's color
    class PointMarker final : public IWidgetDecoration
    {
    public:
        explicit PointMarker(Projection* projection);
        PointMarker() = delete;
        PointMarker(const PointMarker&) = delete;
        PointMarker(PointMarker&&) = delete;
        ~PointMarker() = default;
        auto operator =(const PointMarker&) = delete;
        auto operator =(PointMarker&&) = delete;

        /// @brief Sets the markers' shape. A cross by default
        void SetShape(const PointMarkerShape shape);

        /// @brief Returns the markers' shape.
        PointMarkerShape GetShape() const;

        /// @brief Sets how wide a cross's arms are, in pixels. 2 by default
        void SetStrokeWidth(const f32 width);

        /// @brief Returns how wide a cross's arms are, in pixels
        f32 GetStrokeWidth() const;

        /// @brief Sets whether a marker takes its line's color (the default) or shows its own colors
        /// @bechaml setter
        /// @bechaml name LineColor
        void EnableLineColor(const bool enable);

        /// @brief Returns whether a marker takes its line's color
        bool IsLineColorEnabled() const;

        /// @brief Draws one marker where it was placed last, in its own colors
        void Draw() override;

        /// @brief Sets the size of the box a marker fills, in pixels. 10 by 10 by default. The marker on the hovered line's
        ///        points grows with the line
        void SetSize(const glm::vec2& size) override;

        /// @brief Places the marker. The LineDiagram places it on every data point
        /// @bechaml internal
        void SetPosition(const glm::vec3& position) override;

        /// @brief Turns the marker. The LineDiagram turns it with its track
        /// @bechaml internal
        void SetRotation(const glm::vec3& rotation) override;

        /// @brief Returns the size of the box a marker fills, in pixels
        glm::vec2 GetSize() const override;

        /// @brief Returns where the marker was placed last
        glm::vec3 GetPosition() const override;

        /// @brief Returns how the marker was turned last
        glm::vec3 GetRotation() const override;

    private:
        friend class LineDiagram; //draws one marker per data point, in its line's color
        friend class Line3dGraph; //as LineDiagram, upright on the screen

        /// @brief Draws one marker at position, turned by degrees, in its line's colors or its own, growth pixels larger
        void drawAt(const glm::vec3& position, const f32 degrees, std::span<const glm::vec4> lineColors, const f32 growth);

        /// @brief Draws the shape, size large, in the colors the plane holds
        void drawShape(const glm::vec3& position, const f32 degrees, const glm::vec2& size);

        /// @brief Draws a triangle filling a box of size, its tip turned degrees from pointing up
        void drawTriangle(const glm::vec2& size, const f32 degrees);

        /// @brief Nothing to hand on: the colors go to the plane as each marker draws, its line's or the marker's own
        void setColors() override;

        /// @brief Nothing to hand on: the shape decides the corners
        void setCornerShape() override;

        void setShader() override;

        std::unique_ptr<Plane> _plane { nullptr };
        glm::vec2 _size { 10.0f };
        glm::vec3
            _position { 0.0f },
            _rotation { 0.0f };
        f32 _strokeWidth { 2.0f };
        PointMarkerShape _shape { PointMarkerShape::Cross };
        bool _isLineColorEnabled { true };
    };
}