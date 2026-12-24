#pragma once
#include "config.hpp"
#include <cmath>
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

            f32 _Data[2];
        };

        Vector2() : _X(0.0f), _Y(0.0f) {}
        Vector2(f32 x, f32 y) : _X(x), _Y(y) {}
        explicit Vector2(f32 value) : _X(value), _Y(value) {}
        Vector2(const glm::vec2& vector) : _X(vector.x), _Y(vector.y) {}

        operator glm::vec2() const
        {
            return glm::vec2(_X, _Y);
        }

#if defined(RFG_RENDERER_LIBOGC)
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

        friend Vector2 operator+(const Vector2& left, const Vector2& right)
        {
            return Vector2(left._X + right._X, left._Y + right._Y);
        }

        friend Vector2 operator-(const Vector2& left, const Vector2& right)
        {
            return Vector2(left._X - right._X, left._Y - right._Y);
        }

        friend Vector2 operator*(const Vector2& left, const Vector2& right)
        {
            return Vector2(left._X * right._X, left._Y * right._Y);
        }

        friend Vector2 operator/(const Vector2& left, const Vector2& right)
        {
            return Vector2(left._X / right._X, left._Y / right._Y);
        }

        friend Vector2 operator*(const Vector2& vector, const f32 factor)
        {
            return Vector2(vector._X * factor, vector._Y * factor);
        }

        friend Vector2 operator*(const f32 factor, const Vector2& vector)
        {
            return vector * factor;
        }

        friend Vector2 operator/(const Vector2& vector, const f32 divisor)
        {
            return Vector2(vector._X / divisor, vector._Y / divisor);
        }

        friend bool operator==(const Vector2& left, const Vector2& right)
        {
            return left._X == right._X && left._Y == right._Y;
        }

        Vector2 operator-() const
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

        /// @brief The vector at a length of 1, or all 0 when it has no length
        Vector2 GetNormalized() const
        {
            const f32 length { GetLength() };
            return 0.0f == length ? Vector2() : *this / length;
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