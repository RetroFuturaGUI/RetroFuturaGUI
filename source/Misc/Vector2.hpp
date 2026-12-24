#pragma once
#include "config.hpp"
#include <cmath>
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
#if defined(RFG_RENDERER_LIBOGC)
        explicit Vector2(const guVector& vector) : _X(vector.x), _Y(vector.y) {} //leaves z out
#endif

        Vector2 operator+(const Vector2& other) const
        {
            return Vector2(_X + other._X, _Y + other._Y);
        }

        Vector2 operator-(const Vector2& other) const
        {
            return Vector2(_X - other._X, _Y - other._Y);
        }

        Vector2 operator*(const Vector2& other) const
        {
            return Vector2(_X * other._X, _Y * other._Y);
        }

        Vector2 operator/(const Vector2& other) const
        {
            return Vector2(_X / other._X, _Y / other._Y);
        }

        Vector2 operator*(const f32 factor) const
        {
            return Vector2(_X * factor, _Y * factor);
        }

        Vector2 operator/(const f32 divisor) const
        {
            return Vector2(_X / divisor, _Y / divisor);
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

        bool operator==(const Vector2& other) const
        {
            return _X == other._X && _Y == other._Y;
        }

        f32 DotProduct(const Vector2& other) const
        {
            return _X * other._X + _Y * other._Y;
        }

        f32 GetLength() const
        {
            return std::sqrt(DotProduct(*this));
        }

        /// @brief The vector at a length of 1, or 0, 0 when it has no length
        Vector2 GetNormalized() const
        {
            const f32 length { GetLength() };
            return 0.0f == length ? Vector2() : *this / length;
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