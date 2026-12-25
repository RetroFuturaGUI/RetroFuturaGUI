#pragma once
#include "config.hpp"
#include <cmath>
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
    #include <glm/vec2.hpp>
#elif defined(RFG_RENDERER_LIBOGC)
    #include <ogc/gu.h>
#endif
#if defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable: 4201)
#endif

namespace RetroFuturaGUI
{
    struct Vector2
    {
        union
        {
            struct
            {
                f32 _X;
                f32 _Y;
            };

            struct
            {
                f32 _S;
                f32 _T;
            };

            f32 _Data[2]; //for functions that take the numbers in a row
        };

        constexpr Vector2() : _X(0.0f), _Y(0.0f) {}
        constexpr Vector2(f32 x, f32 y) : _X(x), _Y(y) {}
        constexpr explicit Vector2(f32 value) : _X(value), _Y(value) {}

#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
        constexpr Vector2(const glm::vec2& vector) : _X(vector.x), _Y(vector.y) {}

        operator glm::vec2() const
        {
            return glm::vec2(_X, _Y);
        }
#elif defined(RFG_RENDERER_LIBOGC)
        explicit Vector2(const guVector& vector) : _X(vector.x), _Y(vector.y) {} //leaves z out
#endif

        /// @brief The axis by its number: 0 for x, 1 for y
        f32& operator[](const uSize axis)
        {
            return _Data[axis];
        }

        const f32& operator[](const uSize axis) const
        {
            return _Data[axis];
        }

        friend constexpr Vector2 operator+(const Vector2& left, const Vector2& right)
        {
            return Vector2(left._X + right._X, left._Y + right._Y);
        }

        friend constexpr Vector2 operator-(const Vector2& left, const Vector2& right)
        {
            return Vector2(left._X - right._X, left._Y - right._Y);
        }

        friend constexpr Vector2 operator*(const Vector2& left, const Vector2& right)
        {
            return Vector2(left._X * right._X, left._Y * right._Y);
        }

        friend constexpr Vector2 operator/(const Vector2& left, const Vector2& right)
        {
            return Vector2(left._X / right._X, left._Y / right._Y);
        }

        friend constexpr Vector2 operator+(const Vector2& vector, const f32 number)
        {
            return Vector2(vector._X + number, vector._Y + number);
        }

        friend constexpr Vector2 operator-(const Vector2& vector, const f32 number)
        {
            return Vector2(vector._X - number, vector._Y - number);
        }

        friend constexpr Vector2 operator*(const Vector2& vector, const f32 factor)
        {
            return Vector2(vector._X * factor, vector._Y * factor);
        }

        friend constexpr Vector2 operator*(const f32 factor, const Vector2& vector)
        {
            return vector * factor;
        }

        friend constexpr Vector2 operator/(const Vector2& vector, const f32 divisor)
        {
            return Vector2(vector._X / divisor, vector._Y / divisor);
        }

        friend constexpr bool operator==(const Vector2& left, const Vector2& right)
        {
            return left._X == right._X && left._Y == right._Y;
        }

        constexpr Vector2 operator-() const
        {
            return Vector2(-_X, -_Y);
        }

        Vector2& operator+=(const Vector2& other)
        {
            return *this = *this + other;
        }

        Vector2& operator-=(const Vector2& other)
        {
            return *this = *this - other;
        }

        Vector2& operator*=(const Vector2& other)
        {
            return *this = *this * other;
        }

        Vector2& operator/=(const Vector2& other)
        {
            return *this = *this / other;
        }

        Vector2& operator*=(const f32 factor)
        {
            return *this = *this * factor;
        }

        Vector2& operator/=(const f32 divisor)
        {
            return *this = *this / divisor;
        }

        f32 DotProduct(const Vector2& other) const
        {
            return _X * other._X + _Y * other._Y;
        }

        f32 GetLength() const
        {
            return std::sqrt(DotProduct(*this));
        }

        /// @brief How far the two points lie apart
        f32 GetDistance(const Vector2& other) const
        {
            return (other - *this).GetLength();
        }

        /// @brief The vector at a length of 1, or all 0 when it has no length
        Vector2 GetNormalized() const
        {
            const f32 length { GetLength() };
            return 0.0f == length ? Vector2() : *this * (1.0f / length);
        }

        /// @brief Each axis without its sign
        Vector2 GetAbsolute() const
        {
            return Vector2(std::abs(_X), std::abs(_Y));
        }

        /// @brief Each axis at the largest whole number not above it
        Vector2 GetFloor() const
        {
            return Vector2(std::floor(_X), std::floor(_Y));
        }

        /// @brief Each axis at the smallest whole number not below it
        Vector2 GetCeiling() const
        {
            return Vector2(std::ceil(_X), std::ceil(_Y));
        }

        /// @brief Each axis at the nearest whole number. Halves go away from 0
        Vector2 GetRounded() const
        {
            return Vector2(std::round(_X), std::round(_Y));
        }

        /// @brief Whether no axis lies above the other's
        constexpr bool IsAtMost(const Vector2& other) const
        {
            return _X <= other._X && _Y <= other._Y;
        }

        /// @brief Whether no axis lies below the other's
        constexpr bool IsAtLeast(const Vector2& other) const
        {
            return other.IsAtMost(*this);
        }

        /// @brief The smaller of the two on each axis
        static Vector2 Minimum(const Vector2& first, const Vector2& second)
        {
            return Vector2(std::fmin(first._X, second._X), std::fmin(first._Y, second._Y));
        }

        /// @brief The larger of the two on each axis
        static Vector2 Maximum(const Vector2& first, const Vector2& second)
        {
            return Vector2(std::fmax(first._X, second._X), std::fmax(first._Y, second._Y));
        }

        /// @brief The vector kept between low and high on each axis
        static Vector2 Clamp(const Vector2& vector, const Vector2& low, const Vector2& high)
        {
            return Minimum(Maximum(vector, low), high);
        }

        /// @brief The vector amount of the way from from to to (from at 0, to at 1)
        static Vector2 Interpolate(const Vector2& from, const Vector2& to, const f32 amount)
        {
            return from * (1.0f - amount) + to * amount;
        }

#if defined(RFG_RENDERER_LIBOGC)
        /// @brief For libogc's functions, which have no vector of two floats
        guVector ToGuVector(const f32 z = 0.0f) const
        {
            return guVector { .x = _X, .y = _Y, .z = z };
        }
#endif
    };
}

#if defined(_MSC_VER)
    #pragma warning(pop)
#endif