#pragma once
#include "IntVector2.hpp"
#include "Vector4.hpp"
#include <algorithm>
#if defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable: 4201)
#endif

namespace RetroFuturaGUI
{
    /// @brief A Vector4 of whole numbers, such as a rectangle in pixels: x, y, width and height
    struct IntVector4
    {
        union
        {
            struct
            {
                i32 _X;
                i32 _Y;
                i32 _Z;
                i32 _W;
            };

            i32 _Data[4]; //for functions that take the numbers in a row
        };

        constexpr IntVector4() : _X(0), _Y(0), _Z(0), _W(0) {}
        constexpr IntVector4(i32 x, i32 y, i32 z, i32 w) : _X(x), _Y(y), _Z(z), _W(w) {}
        constexpr IntVector4(const IntVector2& xy, const IntVector2& zw) : _X(xy._X), _Y(xy._Y), _Z(zw._X), _W(zw._Y) {}
        constexpr explicit IntVector4(i32 value) : _X(value), _Y(value), _Z(value), _W(value) {}

        /// @brief Leaves out what comes after the decimal point.
        constexpr explicit IntVector4(const Vector4& vector) : _X(static_cast<i32>(vector._X)), _Y(static_cast<i32>(vector._Y)), _Z(static_cast<i32>(vector._Z)), _W(static_cast<i32>(vector._W)) {}

        constexpr explicit operator Vector4() const
        {
            return Vector4(static_cast<f32>(_X), static_cast<f32>(_Y), static_cast<f32>(_Z), static_cast<f32>(_W));
        }

        /// @brief The axis by its number: 0 for x, 1 for y, 2 for z, 3 for w
        i32& operator[](const uSize axis)
        {
            return _Data[axis];
        }

        const i32& operator[](const uSize axis) const
        {
            return _Data[axis];
        }

        friend constexpr IntVector4 operator+(const IntVector4& left, const IntVector4& right)
        {
            return IntVector4(left._X + right._X, left._Y + right._Y, left._Z + right._Z, left._W + right._W);
        }

        friend constexpr IntVector4 operator-(const IntVector4& left, const IntVector4& right)
        {
            return IntVector4(left._X - right._X, left._Y - right._Y, left._Z - right._Z, left._W - right._W);
        }

        friend constexpr IntVector4 operator*(const IntVector4& left, const IntVector4& right)
        {
            return IntVector4(left._X * right._X, left._Y * right._Y, left._Z * right._Z, left._W * right._W);
        }

        friend constexpr IntVector4 operator/(const IntVector4& left, const IntVector4& right)
        {
            return IntVector4(left._X / right._X, left._Y / right._Y, left._Z / right._Z, left._W / right._W);
        }

        friend constexpr IntVector4 operator*(const IntVector4& vector, const i32 factor)
        {
            return IntVector4(vector._X * factor, vector._Y * factor, vector._Z * factor, vector._W * factor);
        }

        friend constexpr IntVector4 operator/(const IntVector4& vector, const i32 divisor)
        {
            return IntVector4(vector._X / divisor, vector._Y / divisor, vector._Z / divisor, vector._W / divisor);
        }

        friend constexpr bool operator==(const IntVector4& left, const IntVector4& right)
        {
            return left._X == right._X && left._Y == right._Y && left._Z == right._Z && left._W == right._W;
        }

        constexpr IntVector4 operator-() const
        {
            return IntVector4(-_X, -_Y, -_Z, -_W);
        }

        IntVector4& operator+=(const IntVector4& other)
        {
            return *this = *this + other;
        }

        IntVector4& operator-=(const IntVector4& other)
        {
            return *this = *this - other;
        }

        constexpr IntVector2 GetXY() const
        {
            return IntVector2(_X, _Y);
        }

        constexpr IntVector2 GetZW() const
        {
            return IntVector2(_Z, _W);
        }

        /// @brief The smaller of the two on each axis
        static constexpr IntVector4 Minimum(const IntVector4& first, const IntVector4& second)
        {
            return IntVector4(std::min(first._X, second._X), std::min(first._Y, second._Y), std::min(first._Z, second._Z), std::min(first._W, second._W));
        }

        /// @brief The larger of the two on each axis
        static constexpr IntVector4 Maximum(const IntVector4& first, const IntVector4& second)
        {
            return IntVector4(std::max(first._X, second._X), std::max(first._Y, second._Y), std::max(first._Z, second._Z), std::max(first._W, second._W));
        }

        /// @brief The vector kept between low and high on each axis
        static constexpr IntVector4 Clamp(const IntVector4& vector, const IntVector4& low, const IntVector4& high)
        {
            return Minimum(Maximum(vector, low), high);
        }
    };
}

#if defined(_MSC_VER)
    #pragma warning(pop)
#endif