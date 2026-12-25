#pragma once
#include "Vector2.hpp"
#include <algorithm>
#if defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable: 4201)
#endif

namespace RetroFuturaGUI
{
    /// @brief A Vector2 of whole numbers such as a size or a place in pixels
    struct IntVector2
    {
        union
        {
            struct
            {
                i32 _X;
                i32 _Y;
            };

            i32 _Data[2]; //for functions that take the numbers in a row
        };

        constexpr IntVector2() : _X(0), _Y(0) {}
        constexpr IntVector2(i32 x, i32 y) : _X(x), _Y(y) {}
        constexpr explicit IntVector2(i32 value) : _X(value), _Y(value) {}

        /// @brief Leaves out what comes after the decimal point.
        constexpr explicit IntVector2(const Vector2& vector) : _X(static_cast<i32>(vector._X)), _Y(static_cast<i32>(vector._Y)) {}

        constexpr explicit operator Vector2() const
        {
            return Vector2(static_cast<f32>(_X), static_cast<f32>(_Y));
        }

        /// @brief The axis by its number: 0 for x, 1 for y
        i32& operator[](const uSize axis)
        {
            return _Data[axis];
        }

        const i32& operator[](const uSize axis) const
        {
            return _Data[axis];
        }

        friend constexpr IntVector2 operator+(const IntVector2& left, const IntVector2& right)
        {
            return IntVector2(left._X + right._X, left._Y + right._Y);
        }

        friend constexpr IntVector2 operator-(const IntVector2& left, const IntVector2& right)
        {
            return IntVector2(left._X - right._X, left._Y - right._Y);
        }

        friend constexpr IntVector2 operator*(const IntVector2& left, const IntVector2& right)
        {
            return IntVector2(left._X * right._X, left._Y * right._Y);
        }

        friend constexpr IntVector2 operator/(const IntVector2& left, const IntVector2& right)
        {
            return IntVector2(left._X / right._X, left._Y / right._Y);
        }

        friend constexpr IntVector2 operator*(const IntVector2& vector, const i32 factor)
        {
            return IntVector2(vector._X * factor, vector._Y * factor);
        }

        friend constexpr IntVector2 operator/(const IntVector2& vector, const i32 divisor)
        {
            return IntVector2(vector._X / divisor, vector._Y / divisor);
        }

        friend constexpr bool operator==(const IntVector2& left, const IntVector2& right)
        {
            return left._X == right._X && left._Y == right._Y;
        }

        constexpr IntVector2 operator-() const
        {
            return IntVector2(-_X, -_Y);
        }

        IntVector2& operator+=(const IntVector2& other)
        {
            return *this = *this + other;
        }

        IntVector2& operator-=(const IntVector2& other)
        {
            return *this = *this - other;
        }

        /// @brief The smaller of the two on each axis
        static constexpr IntVector2 Minimum(const IntVector2& first, const IntVector2& second)
        {
            return IntVector2(std::min(first._X, second._X), std::min(first._Y, second._Y));
        }

        /// @brief The larger of the two on each axis
        static constexpr IntVector2 Maximum(const IntVector2& first, const IntVector2& second)
        {
            return IntVector2(std::max(first._X, second._X), std::max(first._Y, second._Y));
        }

        /// @brief The vector kept between low and high on each axis
        static constexpr IntVector2 Clamp(const IntVector2& vector, const IntVector2& low, const IntVector2& high)
        {
            return Minimum(Maximum(vector, low), high);
        }
    };
}

#if defined(_MSC_VER)
    #pragma warning(pop)
#endif