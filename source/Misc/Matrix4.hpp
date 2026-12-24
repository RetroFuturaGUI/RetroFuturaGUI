#pragma once
#include "Vector4.hpp"
#include "Vector3.hpp"
#include <glm/glm.hpp>
#if defined(RFG_RENDERER_LIBOGC)
    #include <ogc/gu.h>
#endif

namespace RetroFuturaGUI
{
    /// @brief A 4 by 4 matrix
    class Matrix4 final
    {
    public:
        Matrix4() = default;
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
        Matrix4(const glm::mat4& matrix) : _matrix(matrix) {}

        operator const glm::mat4&() const
        {
            return _matrix;
        }
#elif defined(RFG_RENDERER_LIBOGC)
        //From and to glm's columns, for the classes that still work with it
        Matrix4(const glm::mat4& matrix);
        operator glm::mat4() const;

        Matrix4(const Mtx44& matrix);

        /// @brief The 3 by 4 matrix with 0, 0, 0, 1 as its last row
        Matrix4(const Mtx& matrix);
#endif

        /// @brief The matrix that moves by the offset
        static Matrix4 Translation(const Vector3& offset);

        /// @brief The matrix that scales each axis by its factor
        static Matrix4 Scaling(const Vector3& factors);

        /// @brief The matrix that turns around X first, then Y, then Z, by the angles in degrees
        static Matrix4 Rotation(const Vector3& degrees);

        /// @brief Both in one: what it's applied to goes through right first, then through this
        Matrix4 operator*(const Matrix4& right) const;
        Vector4 operator*(const Vector4& vector) const;

        /// @brief The 16 values in the order the renderer's shaders take them: column by column for OpenGL, row by row for libogc
        const f32* GetData() const;

#if defined(RFG_RENDERER_LIBOGC)
        /// @brief The matrix as libogc's functions take an Mtx44 or an Mtx, to read it or to write into it. As an Mtx only the
        ///        upper three rows count, so a projection has to go where an Mtx44 is taken
        MtxP GetMtx();
        const f32 (*GetMtx() const)[4];
#endif

    private:
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
        glm::mat4 _matrix { 1.0f };
#elif defined(RFG_RENDERER_LIBOGC)
        Mtx44 _matrix
        {
            { 1.0f, 0.0f, 0.0f, 0.0f },
            { 0.0f, 1.0f, 0.0f, 0.0f },
            { 0.0f, 0.0f, 1.0f, 0.0f },
            { 0.0f, 0.0f, 0.0f, 1.0f }
        };
#endif
    };
}