#pragma once
#include "Vector2.hpp"
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
    #include <glm/mat2x2.hpp>
#endif

namespace RetroFuturaGUI
{
    /// @brief A 2 by 2 matrix
    class Matrix2 final
    {
    public:
        Matrix2() = default;
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
        Matrix2(const glm::mat2& matrix) : _matrix(matrix) {}

        operator const glm::mat2&() const
        {
            return _matrix;
        }
#endif

        /// @brief Both in one: what it's applied to goes through right first, then through this
        Matrix2 operator*(const Matrix2& right) const;
        Vector2 operator*(const Vector2& vector) const;

        /// @brief The 4 values in the order the renderer's shaders take them: column by column for OpenGL, row by row for libogc
        const f32* GetData() const;

    private:
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
        glm::mat2 _matrix { 1.0f };
#elif defined(RFG_RENDERER_LIBOGC)
        f32 _matrix[2][2] //libogc has no 2 by 2 matrix
        {
            { 1.0f, 0.0f },
            { 0.0f, 1.0f }
        };
#endif
    };
}