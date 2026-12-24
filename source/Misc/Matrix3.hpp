#pragma once
#include "Vector3.hpp"
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
    #include <glm/glm.hpp>
#elif defined(RFG_RENDERER_LIBOGC)
    #include <ogc/gu.h>
#endif

namespace RetroFuturaGUI
{
    /// @brief A 3 by 3 matrix
    class Matrix3 final
    {
    public:
        Matrix3() = default;
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
        Matrix3(const glm::mat3& matrix) : _matrix(matrix) {}

        operator const glm::mat3&() const
        {
            return _matrix;
        }
#elif defined(RFG_RENDERER_LIBOGC)
        Matrix3(const Mtx33& matrix);
#endif

        /// @brief Both in one: what it's applied to goes through right first, then through this
        Matrix3 operator*(const Matrix3& right) const;
        Vector3 operator*(const Vector3& vector) const;

        /// @brief The 9 values in the order the renderer's shaders take them: column by column for OpenGL, row by row for libogc
        const f32* GetData() const;

#if defined(RFG_RENDERER_LIBOGC)
        /// @brief The matrix as libogc's functions take an Mtx33, to read it or to write into it
        Mtx33P GetMtx33();
        const f32 (*GetMtx33() const)[3];
#endif

    private:
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
        glm::mat3 _matrix { 1.0f };
#elif defined(RFG_RENDERER_LIBOGC)
        Mtx33 _matrix
        {
            { 1.0f, 0.0f, 0.0f },
            { 0.0f, 1.0f, 0.0f },
            { 0.0f, 0.0f, 1.0f }
        };
#endif
    };
}