#pragma once
#include "Vector2.hpp"
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
    #include <glm/vec3.hpp>
#elif defined(RFG_RENDERER_LIBOGC)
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

            f32 _Data[3]; //for functions that take the numbers in a row
#if defined(RFG_RENDERER_LIBOGC)
            guVector _GuVector; //guVecAdd(&a._GuVector, &b._GuVector, &sum._GuVector)
#endif
        };

        constexpr Vector3() : _X(0.0f), _Y(0.0f), _Z(0.0f) {}
        constexpr Vector3(f32 x, f32 y, f32 z) : _X(x), _Y(y), _Z(z) {}
        constexpr explicit Vector3(f32 value) : _X(value), _Y(value), _Z(value) {}
        constexpr Vector3(const Vector2& xy, f32 z) : _X(xy._X), _Y(xy._Y), _Z(z) {}

#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
        constexpr Vector3(const glm::vec3& vector) : _X(vector.x), _Y(vector.y), _Z(vector.z) {}

        operator glm::vec3() const
        {
            return glm::vec3(_X, _Y, _Z);
        }
#elif defined(RFG_RENDERER_LIBOGC)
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

        friend constexpr Vector3 operator+(const Vector3& left, const Vector3& right)
        {
            return Vector3(left._X + right._X, left._Y + right._Y, left._Z + right._Z);
        }

        friend constexpr Vector3 operator-(const Vector3& left, const Vector3& right)
        {
            return Vector3(left._X - right._X, left._Y - right._Y, left._Z - right._Z);
        }

        friend constexpr Vector3 operator*(const Vector3& left, const Vector3& right)
        {
            return Vector3(left._X * right._X, left._Y * right._Y, left._Z * right._Z);
        }

        friend constexpr Vector3 operator/(const Vector3& left, const Vector3& right)
        {
            return Vector3(left._X / right._X, left._Y / right._Y, left._Z / right._Z);
        }

        friend constexpr Vector3 operator+(const Vector3& vector, const f32 number)
        {
            return Vector3(vector._X + number, vector._Y + number, vector._Z + number);
        }

        friend constexpr Vector3 operator-(const Vector3& vector, const f32 number)
        {
            return Vector3(vector._X - number, vector._Y - number, vector._Z - number);
        }

        friend constexpr Vector3 operator*(const Vector3& vector, const f32 factor)
        {
            return Vector3(vector._X * factor, vector._Y * factor, vector._Z * factor);
        }

        friend constexpr Vector3 operator*(const f32 factor, const Vector3& vector)
        {
            return vector * factor;
        }

        friend constexpr Vector3 operator/(const Vector3& vector, const f32 divisor)
        {
            return Vector3(vector._X / divisor, vector._Y / divisor, vector._Z / divisor);
        }

        friend constexpr bool operator==(const Vector3& left, const Vector3& right)
        {
            return left._X == right._X && left._Y == right._Y && left._Z == right._Z;
        }

        constexpr Vector3 operator-() const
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

        Vector3& operator*=(const Vector3& other)
        {
            return *this = *this * other;
        }

        Vector3& operator/=(const Vector3& other)
        {
            return *this = *this / other;
        }

        Vector3& operator*=(const f32 factor)
        {
            return *this = *this * factor;
        }

        Vector3& operator/=(const f32 divisor)
        {
            return *this = *this / divisor;
        }

        constexpr Vector2 GetXY() const
        {
            return Vector2(_X, _Y);
        }

        f32 DotProduct(const Vector3& other) const
        {
            return _X * other._X + _Y * other._Y + _Z * other._Z;
        }

        /// @brief The vector standing upright on both, as long as the area they span
        Vector3 CrossProduct(const Vector3& other) const
        {
            return Vector3(_Y * other._Z - _Z * other._Y, _Z * other._X - _X * other._Z, _X * other._Y - _Y * other._X);
        }

        f32 GetLength() const
        {
            return std::sqrt(DotProduct(*this));
        }

        /// @brief How far the two points lie apart
        f32 GetDistance(const Vector3& other) const
        {
            return (other - *this).GetLength();
        }

        /// @brief The vector at a length of 1, or all 0 when it has no length
        Vector3 GetNormalized() const
        {
            const f32 length { GetLength() };
            return 0.0f == length ? Vector3() : *this * (1.0f / length);
        }

        /// @brief Each axis without its sign
        Vector3 GetAbsolute() const
        {
            return Vector3(std::abs(_X), std::abs(_Y), std::abs(_Z));
        }

        /// @brief Each axis at the largest whole number not above it
        Vector3 GetFloor() const
        {
            return Vector3(std::floor(_X), std::floor(_Y), std::floor(_Z));
        }

        /// @brief Each axis at the smallest whole number not below it
        Vector3 GetCeiling() const
        {
            return Vector3(std::ceil(_X), std::ceil(_Y), std::ceil(_Z));
        }

        /// @brief Each axis at the nearest whole number. Halves go away from 0
        Vector3 GetRounded() const
        {
            return Vector3(std::round(_X), std::round(_Y), std::round(_Z));
        }

        /// @brief Whether no axis lies above the other's
        constexpr bool IsAtMost(const Vector3& other) const
        {
            return _X <= other._X && _Y <= other._Y && _Z <= other._Z;
        }

        /// @brief Whether no axis lies below the other's
        constexpr bool IsAtLeast(const Vector3& other) const
        {
            return other.IsAtMost(*this);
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

        /// @brief The vector kept between low and high on each axis
        static Vector3 Clamp(const Vector3& vector, const Vector3& low, const Vector3& high)
        {
            return Minimum(Maximum(vector, low), high);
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