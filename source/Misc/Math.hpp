#pragma once
#include "config.hpp"
#include "Vector3.hpp"
#include <chrono>

namespace RetroFuturaGUI
{
    class Window;

    /// @brief Math for .bechaml formulas (Math.Sine(…)), usable from C++ as well. Angles are in degrees, and everything is
    ///        worked out in f64, so a time in milliseconds keeps its precision for days
    class Math final
    {
    public:
        Math() = delete;

        static constexpr f64
            Pi { 3.14159265358979323846 },
            Tau { 6.28318530717958647692 },
            Euler { 2.71828182845904523536 },
            GoldenRatio { 1.618033988749 };

        /// @brief The angle in radians, for drawing. The other functions take degrees
        static constexpr f32 DegreesToRadians(const f32 degrees)
        {
            return degrees * static_cast<f32>(Pi / 180.0);
        }

        static constexpr Vector3 DegreesToRadians(const Vector3& degrees)
        {
            return degrees * static_cast<f32>(Pi / 180.0);
        }

        /// @brief The angle in degrees, from one that drawing worked out in radians
        static constexpr f32 RadiansToDegrees(const f32 radians)
        {
            return radians * static_cast<f32>(180.0 / Pi);
        }

        static constexpr Vector3 RadiansToDegrees(const Vector3& radians)
        {
            return radians * static_cast<f32>(180.0 / Pi);
        }

        /// @brief The sine of an angle in degrees, any angle, exact at multiples of 90° (Sine(180) is 0)
        static f64 Sine(const f64 degrees);

        /// @brief The cosine of an angle in degrees, any angle, exact at multiples of 90° (Cosine(90) is 0=
        static f64 Cosine(const f64 degrees);

        /// @brief The tangent of an angle in degrees, any angle: Tangent(45) is 1, +infinity at 90° + k × 180°
        static f64 Tangent(const f64 degrees);

        /// @brief The cotangent of an angle in degrees, any angle: Cotangent(45) is 1, +infinity at k × 180°
        static f64 Cotangent(const f64 degrees);

        /// @brief The angle, in degrees, whose sine is the value: from -90 to 90. Nothing (NaN) outside -1 to 1
        static f64 ArcSine(const f64 value);

        /// @brief The angle, in degrees, whose cosine is the value: from 0 to 180. Nothing (NaN) outside -1 to 1
        static f64 ArcCosine(const f64 value);

        /// @brief The angle, in degrees, whose tangent is the value (from -90 to 90)
        static f64 ArcTangent(const f64 value);

        /// @brief The angle, in degrees, from the X axis to the point (x, y (from -180 to 180))
        static f64 ArcTangent(const f64 y, const f64 x);

        /// @brief The value without its sign
        static f64 Absolute(const f64 value);

        /// @brief The smaller of the two
        static f64 Minimum(const f64 first, const f64 second);

        /// @brief The larger of the two
        static f64 Maximum(const f64 first, const f64 second);

        /// @brief The value kept between low and high
        static f64 Clamp(const f64 value, const f64 low, const f64 high);

        /// @brief The value amount of the way from from to to (from at 0, to at 1)
        static f64 Interpolate(const f64 from, const f64 to, const f64 amount);

        /// @brief The largest whole number not above the value
        static f64 Floor(const f64 value);

        /// @brief The value less its Floor. From 0 to just below 1
        static f64 FractionalPart(const f64 value);

        /// @brief The square root. Nothing (NaN) below 0
        static f64 SquareRoot(const f64 value);

        /// @brief The base raised to the exponent
        static f64 Power(const f64 base, const f64 exponent);

        /// @brief Euler's number raised to the value
        static f64 Exponential(const f64 value);

        /// @brief The natural logarithm, to Euler's number. -infinity at 0, nothing (NaN) below
        static f64 Logarithm(const f64 value);

        /// @brief The logarithm to the given base.
        static f64 Logarithm(const f64 value, const f64 base);

        /// @brief The milliseconds since the app started, as the current frame started: the same for everything a frame works
        ///        out, so a formula over a grid sees one time
        static f64 CurrentTime();

    private:
        friend class Window; //starts each frame

        /// @brief The angle brought to 0° up to 360°
        static f64 wrapDegrees(const f64 degrees);

        /// @brief Takes the time the frame starts at. The first window's Update calls it once a frame
        static void startFrame();

        static inline const std::chrono::steady_clock::time_point _startTime { std::chrono::steady_clock::now() };
        static inline f64 _frameTime { 0.0 };
    };
}