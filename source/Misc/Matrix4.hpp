#pragma once
#include "Vector4.hpp"
#include "Vector3.hpp"
#include "Matrix3.hpp"
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
    #include <glm/mat4x4.hpp>
#elif defined(RFG_RENDERER_LIBOGC)
    #include <ogc/gu.h>
#endif

namespace RetroFuturaGUI
{
    /// @brief A 4 by 4 matrix
    class Matrix4 final
    {
    public:
        Matrix4() = default;

        /// @brief From its columns: what x, y, z and w of a vector are turned into
        Matrix4(const Vector4& first, const Vector4& second, const Vector4& third, const Vector4& fourth);

        /// @brief The matrix that turns and scales as the 3 by 3 matrix does without a move
        explicit Matrix4(const Matrix3& matrix);

#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
        Matrix4(const glm::mat4& matrix) : _matrix(matrix) {}

        operator const glm::mat4&() const
        {
            return _matrix;
        }
#elif defined(RFG_RENDERER_LIBOGC)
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

        /// @brief The matrix that shows a box without perspective. Left to right and bottom to top fill the view, seen along -z
        ///        from nearDistance to farDistance in front of the eye. Depth ends up between -1 and 1 for every renderer
        static Matrix4 Orthographic(const f32 left, const f32 right, const f32 bottom, const f32 top, const f32 nearDistance, const f32 farDistance);

        /// @brief The matrix of an eye at 0 looking along -z in perspective, with the edges the view has at nearDistance
        static Matrix4 Frustum(const f32 left, const f32 right, const f32 bottom, const f32 top, const f32 nearDistance, const f32 farDistance);

        /// @brief The matrix of an eye at 0 looking along -z in perspective
        /// @param degrees How far the view opens from its bottom to its top
        /// @param aspect The view's width divided by its height
        static Matrix4 Perspective(const f32 degrees, const f32 aspect, const f32 nearDistance, const f32 farDistance);

        /// @brief The matrix that brings an eye to 0, looking at target along -z, with up pointing up
        static Matrix4 LookAt(const Vector3& eye, const Vector3& target, const Vector3& up);

        /// @brief Both in one: what it's applied to goes through right first, then through this
        Matrix4 operator*(const Matrix4& right) const;
        Vector4 operator*(const Vector4& vector) const;

        /// @brief Whether every value is the same.
        bool operator==(const Matrix4& other) const;

        /// @brief The matrix that undoes this one. Only for one that can be undone, so not for one that flattens an axis
        Matrix4 GetInverse() const;

        /// @brief The matrix with its rows as columns
        Matrix4 GetTransposed() const;

        /// @brief The angles in degrees that Rotation takes to turn the same way. Of a matrix that only turns and moves
        Vector3 GetRotation() const;

        /// @brief What it turns and scales by without the move
        Matrix3 GetMatrix3() const;

        /// @brief One of its values both counted from 0
        f32 GetValue(const uSize row, const uSize column) const;
        void SetValue(const uSize row, const uSize column, const f32 value);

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