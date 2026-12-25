#pragma once
#include "Vector3.hpp"
#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
    #include <glm/vec4.hpp>
#elif defined(RFG_RENDERER_LIBOGC)
    #include <ogc/gu.h>
#endif
#if defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable: 4201)
#endif

namespace RetroFuturaGUI
{
    struct Vector4
    {
        union
        {
            struct
            {
                f32 _X;
                f32 _Y;
                f32 _Z;
                f32 _W;
            };

            struct
            {
                f32 _R;
                f32 _G;
                f32 _B;
                f32 _A;
            };

            struct
            {
                f32 _S;
                f32 _T;
                f32 _P;
                f32 _Q;
            };

            f32 _Data[4]; //for functions that take the numbers in a row
#if defined(RFG_RENDERER_LIBOGC)
            guQuaternion _GuQuaternion; //four-float-type used for quaternions
#endif
        };

        constexpr Vector4() : _X(0.0f), _Y(0.0f), _Z(0.0f), _W(0.0f) {}
        constexpr Vector4(f32 x, f32 y, f32 z, f32 w) : _X(x), _Y(y), _Z(z), _W(w) {}
        constexpr Vector4(const Vector3& xyz, f32 w) : _X(xyz._X), _Y(xyz._Y), _Z(xyz._Z), _W(w) {}
        constexpr Vector4(const Vector2& xy, f32 z, f32 w) : _X(xy._X), _Y(xy._Y), _Z(z), _W(w) {}
        constexpr Vector4(const Vector2& xy, const Vector2& zw) : _X(xy._X), _Y(xy._Y), _Z(zw._X), _W(zw._Y) {}
        constexpr explicit Vector4(f32 value) : _X(value), _Y(value), _Z(value), _W(value) {}

#if defined(RFG_RENDERER_OPENGL) || defined(RFG_RENDERER_OPENGL_ES)
        constexpr Vector4(const glm::vec4& vector) : _X(vector.x), _Y(vector.y), _Z(vector.z), _W(vector.w) {}

        operator glm::vec4() const
        {
            return glm::vec4(_X, _Y, _Z, _W);
        }
#elif defined(RFG_RENDERER_LIBOGC)
        Vector4(const guQuaternion& quaternion) : _GuQuaternion(quaternion) {}
#endif

        /// @brief The axis by its number: 0 for x, 1 for y, 2 for z, 3 for w
        f32& operator[](const uSize axis)
        {
            return _Data[axis];
        }

        const f32& operator[](const uSize axis) const
        {
            return _Data[axis];
        }

        friend constexpr Vector4 operator+(const Vector4& left, const Vector4& right)
        {
            return Vector4(left._X + right._X, left._Y + right._Y, left._Z + right._Z, left._W + right._W);
        }

        friend constexpr Vector4 operator-(const Vector4& left, const Vector4& right)
        {
            return Vector4(left._X - right._X, left._Y - right._Y, left._Z - right._Z, left._W - right._W);
        }

        friend constexpr Vector4 operator*(const Vector4& left, const Vector4& right)
        {
            return Vector4(left._X * right._X, left._Y * right._Y, left._Z * right._Z, left._W * right._W);
        }

        friend constexpr Vector4 operator/(const Vector4& left, const Vector4& right)
        {
            return Vector4(left._X / right._X, left._Y / right._Y, left._Z / right._Z, left._W / right._W);
        }

        friend constexpr Vector4 operator+(const Vector4& vector, const f32 number)
        {
            return Vector4(vector._X + number, vector._Y + number, vector._Z + number, vector._W + number);
        }

        friend constexpr Vector4 operator-(const Vector4& vector, const f32 number)
        {
            return Vector4(vector._X - number, vector._Y - number, vector._Z - number, vector._W - number);
        }

        friend constexpr Vector4 operator*(const Vector4& vector, const f32 factor)
        {
            return Vector4(vector._X * factor, vector._Y * factor, vector._Z * factor, vector._W * factor);
        }

        friend constexpr Vector4 operator*(const f32 factor, const Vector4& vector)
        {
            return vector * factor;
        }

        friend constexpr Vector4 operator/(const Vector4& vector, const f32 divisor)
        {
            return Vector4(vector._X / divisor, vector._Y / divisor, vector._Z / divisor, vector._W / divisor);
        }

        friend constexpr bool operator==(const Vector4& left, const Vector4& right)
        {
            return left._X == right._X && left._Y == right._Y && left._Z == right._Z && left._W == right._W;
        }

        constexpr Vector4 operator-() const
        {
            return Vector4(-_X, -_Y, -_Z, -_W);
        }

        Vector4& operator+=(const Vector4& other)
        {
            return *this = *this + other;
        }

        Vector4& operator-=(const Vector4& other)
        {
            return *this = *this - other;
        }

        Vector4& operator*=(const Vector4& other)
        {
            return *this = *this * other;
        }

        Vector4& operator/=(const Vector4& other)
        {
            return *this = *this / other;
        }

        Vector4& operator*=(const f32 factor)
        {
            return *this = *this * factor;
        }

        Vector4& operator/=(const f32 divisor)
        {
            return *this = *this / divisor;
        }

        constexpr Vector2 GetXY() const
        {
            return Vector2(_X, _Y);
        }

        constexpr Vector3 GetXYZ() const
        {
            return Vector3(_X, _Y, _Z);
        }

        constexpr Vector2 GetZW() const
        {
            return Vector2(_Z, _W);
        }

        f32 DotProduct(const Vector4& other) const
        {
            return _X * other._X + _Y * other._Y + _Z * other._Z + _W * other._W;
        }

        f32 GetLength() const
        {
            return std::sqrt(DotProduct(*this));
        }

        /// @brief How far the two points lie apart.
        f32 GetDistance(const Vector4& other) const
        {
            return (other - *this).GetLength();
        }

        /// @brief The vector at a length of 1, or all 0 when it has no length
        Vector4 GetNormalized() const
        {
            const f32 length { GetLength() };
            return 0.0f == length ? Vector4() : *this * (1.0f / length);
        }

        /// @brief Each axis without its sign
        Vector4 GetAbsolute() const
        {
            return Vector4(std::abs(_X), std::abs(_Y), std::abs(_Z), std::abs(_W));
        }

        /// @brief Each axis at the largest whole number not above it
        Vector4 GetFloor() const
        {
            return Vector4(std::floor(_X), std::floor(_Y), std::floor(_Z), std::floor(_W));
        }

        /// @brief Each axis at the smallest whole number not below it
        Vector4 GetCeiling() const
        {
            return Vector4(std::ceil(_X), std::ceil(_Y), std::ceil(_Z), std::ceil(_W));
        }

        /// @brief Each axis at the nearest whole number. Halves go away from 0
        Vector4 GetRounded() const
        {
            return Vector4(std::round(_X), std::round(_Y), std::round(_Z), std::round(_W));
        }

        /// @brief Whether no axis lies above the other's
        constexpr bool IsAtMost(const Vector4& other) const
        {
            return _X <= other._X && _Y <= other._Y && _Z <= other._Z && _W <= other._W;
        }

        /// @brief Whether no axis lies below the other's
        constexpr bool IsAtLeast(const Vector4& other) const
        {
            return other.IsAtMost(*this);
        }

        /// @brief The smaller of the two on each axis
        static Vector4 Minimum(const Vector4& first, const Vector4& second)
        {
            return Vector4(std::fmin(first._X, second._X), std::fmin(first._Y, second._Y), std::fmin(first._Z, second._Z), std::fmin(first._W, second._W));
        }

        /// @brief The larger of the two on each axis
        static Vector4 Maximum(const Vector4& first, const Vector4& second)
        {
            return Vector4(std::fmax(first._X, second._X), std::fmax(first._Y, second._Y), std::fmax(first._Z, second._Z), std::fmax(first._W, second._W));
        }

        /// @brief The vector kept between low and high on each axis
        static Vector4 Clamp(const Vector4& vector, const Vector4& low, const Vector4& high)
        {
            return Minimum(Maximum(vector, low), high);
        }

        /// @brief The vector amount of the way from from to to (from at 0, to at 1)
        static Vector4 Interpolate(const Vector4& from, const Vector4& to, const f32 amount)
        {
            return from * (1.0f - amount) + to * amount;
        }
    };
}

#if defined(_MSC_VER)
    #pragma warning(pop)
#endif