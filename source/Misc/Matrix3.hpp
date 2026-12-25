#pragma once
#include "Vector3.hpp"
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
    #include <glm/mat3x3.hpp>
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

        /// @brief From its columns. What x, y and z of a vector are turned into
        Matrix3(const Vector3& first, const Vector3& second, const Vector3& third);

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

        /// @brief Whether every value is the same
        bool operator==(const Matrix3& other) const;

        /// @brief The matrix that undoes this one. Only for one that can be undone, so not for one whose GetDeterminant is 0
        Matrix3 GetInverse() const;

        /// @brief The matrix with its rows as columns
        Matrix3 GetTransposed() const;

        /// @brief How many times larger it makes a space. 0 when it flattens one, below 0 when it mirrors
        f32 GetDeterminant() const;

        /// @brief One of its values. Both counted from 0
        f32 GetValue(const uSize row, const uSize column) const;
        void SetValue(const uSize row, const uSize column, const f32 value);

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