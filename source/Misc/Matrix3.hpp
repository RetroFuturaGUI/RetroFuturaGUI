#pragma once
#include "Vector3.hpp"
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
    #include <glm/glm.hpp>
#endif

namespace RetroFuturaGUI
{
    /// @brief A 3 by 3 matrix
    class Matrix3 final
    {
    public:
        Matrix3() = default;

        /// @brief Both in one: what it's applied to goes through right first, then through this
        Matrix3 operator*(const Matrix3& right) const;
        Vector3 operator*(const Vector3& vector) const;

        /// @brief The 9 values in the order the renderer's shaders take them: column by column for OpenGL
        const f32* GetData() const;

    private:
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
        glm::mat3 _matrix { 1.0f };
#endif
    };
}