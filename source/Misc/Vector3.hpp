#pragma once
#include "Vector2.hpp"
#include <glm/glm.hpp>
#if defined(RFG_RENDERER_LIBOGC)
    #include <ogc/gu.h>
#endif
#if defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable: 4201)
#endif

namespace RetroFuturaGUI
{
    struct Vector3
    {
        union
        {
            struct
            {
                f32 _X;
                f32 _Y;
                f32 _Z;
            };

            struct
            {
                f32 _R;
                f32 _G;
                f32 _B;
            };

            struct
            {
                f32 _S;
                f32 _T;
                f32 _P;
            };

            f32 _Data[3];
#if defined(RFG_RENDERER_LIBOGC)
            guVector _GuVector; //guVecAdd(&a._GuVector, &b._GuVector, &sum._GuVector)
#endif
        };

        Vector3() : _X(0.0f), _Y(0.0f), _Z(0.0f) {}
        Vector3(f32 x, f32 y, f32 z) : _X(x), _Y(y), _Z(z) {}
        explicit Vector3(f32 value) : _X(value), _Y(value), _Z(value) {}
        Vector3(const Vector2& xy, f32 z) : _X(xy._X), _Y(xy._Y), _Z(z) {}
        Vector3(const glm::vec3& vector) : _X(vector.x), _Y(vector.y), _Z(vector.z) {}

        operator glm::vec3() const
        {
            return glm::vec3(_X, _Y, _Z);
        }

#if defined(RFG_RENDERER_LIBOGC)
        Vector3(const guVector& vector) : _GuVector(vector) {}
#endif

        /// @brief The axis by its number: 0 for x, 1 for y, 2 for z
        f32& operator[](const uSize axis)
        {
            return _Data[axis];
        }

        const f32& operator[](const uSize axis) const
        {
            return _Data[axis];
        }

        friend Vector3 operator+(const Vector3& left, const Vector3& right)
        {
            return Vector3(left._X + right._X, left._Y + right._Y, left._Z + right._Z);
        }

        friend Vector3 operator-(const Vector3& left, const Vector3& right)
        {
            return Vector3(left._X - right._X, left._Y - right._Y, left._Z - right._Z);
        }

        friend Vector3 operator*(const Vector3& left, const Vector3& right)
        {
            return Vector3(left._X * right._X, left._Y * right._Y, left._Z * right._Z);
        }

        friend Vector3 operator/(const Vector3& left, const Vector3& right)
        {
            return Vector3(left._X / right._X, left._Y / right._Y, left._Z / right._Z);
        }

        friend Vector3 operator*(const Vector3& vector, const f32 factor)
        {
            return Vector3(vector._X * factor, vector._Y * factor, vector._Z * factor);
        }

        friend Vector3 operator*(const f32 factor, const Vector3& vector)
        {
            return vector * factor;
        }

        friend Vector3 operator/(const Vector3& vector, const f32 divisor)
        {
            return Vector3(vector._X / divisor, vector._Y / divisor, vector._Z / divisor);
        }

        friend bool operator==(const Vector3& left, const Vector3& right)
        {
            return left._X == right._X && left._Y == right._Y && left._Z == right._Z;
        }

        Vector3 operator-() const
        {
            return Vector3(-_X, -_Y, -_Z);
        }

        Vector3& operator+=(const Vector3& other)
        {
            return *this = *this + other;
        }

        Vector3& operator-=(const Vector3& other)
        {
            return *this = *this - other;
        }

        Vector3& operator*=(const f32 factor)
        {
            return *this = *this * factor;
        }

        Vector3& operator/=(const f32 divisor)
        {
            return *this = *this / divisor;
        }

        Vector2 GetXY() const
        {
            return Vector2(_X, _Y);
        }

        f32 DotProduct(const Vector3& other) const
        {
            return _X * other._X + _Y * other._Y + _Z * other._Z;
        }

        f32 GetLength() const
        {
            return std::sqrt(DotProduct(*this));
        }

        /// @brief The vector at a length of 1, or all 0 when it has no length
        Vector3 GetNormalized() const
        {
            const f32 length { GetLength() };
            return 0.0f == length ? Vector3() : *this / length;
        }

        /// @brief The smaller of the two on each axis
        static Vector3 Minimum(const Vector3& first, const Vector3& second)
        {
            return Vector3(std::fmin(first._X, second._X), std::fmin(first._Y, second._Y), std::fmin(first._Z, second._Z));
        }

        /// @brief The larger of the two on each axis
        static Vector3 Maximum(const Vector3& first, const Vector3& second)
        {
            return Vector3(std::fmax(first._X, second._X), std::fmax(first._Y, second._Y), std::fmax(first._Z, second._Z));
        }

        /// @brief The vector amount of the way from from to to (from at 0, to at 1)
        static Vector3 Interpolate(const Vector3& from, const Vector3& to, const f32 amount)
        {
            return from * (1.0f - amount) + to * amount;
        }
    };
}

#if defined(_MSC_VER)
    #pragma warning(pop)
#endif
