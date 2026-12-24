#pragma once
#include "Vector4.hpp"
#include "Vector3.hpp"
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
    #include <glm/glm.hpp>
#endif

namespace RetroFuturaGUI
{
    /// @brief A 4 by 4 matrix
    class Matrix4 final
    {
    public:
        Matrix4() = default;

        /// @brief The matrix that moves by the offset
        static Matrix4 Translation(const Vector3& offset);

        /// @brief The matrix that scales each axis by its factor
        static Matrix4 Scaling(const Vector3& factors);

        /// @brief The matrix that turns around X first, then Y, then Z, by the angles in degrees
        static Matrix4 Rotation(const Vector3& degrees);

        /// @brief Both in one: what it's applied to goes through right first, then through this
        Matrix4 operator*(const Matrix4& right) const;
        Vector4 operator*(const Vector4& vector) const;

        /// @brief The 16 values in the order the renderer's shaders take them: column by column for OpenGL
        const f32* GetData() const;

    private:
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
        glm::mat4 _matrix { 1.0f };
#endif
    };
}