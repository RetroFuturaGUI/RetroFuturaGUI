#pragma once
#include "IRectangle.hpp"
#include <array>
#include <span>

namespace RetroFuturaGUI
{
    /// @brief One rectangle of what a ShapeCut keeps, in the same space as the cut's own position
    struct CutShape
    {
        glm::vec2
            _Center { 0.0f },
            _Size { 0.0f };
        glm::vec4 _CornerRadii { 0.0f }; //clockwise from the top-left
        CutCorners _CutCorners { CutCorners::None };
    };

    /// @brief Erases everything drawn under it outside its shapes, edges smoothed: what it covers keeps only as much color
    ///        and alpha as the shapes cover of each pixel. A window cuts its rounded corners with it
    class ShapeCut final : public IRectangle
    {
    public:
        /// @brief Constructs a ShapeCut that draws using the given projection. It keeps nothing until it has shapes
        ShapeCut(Projection* projection);

        /// @brief Erases what lies under its size and position, outside the shapes. Ignores depth, and leaves depth and blending as they were
        void Draw() override;

        /// @brief Sets what is kept: the shapes together, the first _maxShapeCount of them
        void SetShapes(std::span<const CutShape> shapes);

    private:
        static constexpr uSize _maxShapeCount { 2 }; //as MAX_SHAPES in ShapeCut.fs
        std::array<CutShape, _maxShapeCount> _shapes {};
        uSize _shapeCount { 0 };
    };
}