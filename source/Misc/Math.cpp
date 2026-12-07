#include "Math.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

f64 RetroFuturaGUI::Math::wrapDegrees(const f64 degrees)
{
    const f64 wrapped { std::fmod(degrees, 360.0) };
    return 0.0 > wrapped ? wrapped + 360.0 : wrapped;
}

f64 RetroFuturaGUI::Math::Sine(const f64 degrees)
{
    const f64 wrapped { wrapDegrees(degrees) };

    if(0.0 == wrapped || 180.0 == wrapped)
        return 0.0;

    if(90.0 == wrapped)
        return 1.0;

    if(270.0 == wrapped)
        return -1.0;

    return std::sin(wrapped * Pi / 180.0);
}

f64 RetroFuturaGUI::Math::Cosine(const f64 degrees)
{
    return Sine(degrees + 90.0);
}

f64 RetroFuturaGUI::Math::Tangent(const f64 degrees)
{
    const f64 wrapped { std::fmod(wrapDegrees(degrees), 180.0) };

    if(0.0 == wrapped)
        return 0.0;

    if(90.0 == wrapped)
        return std::numeric_limits<f64>::infinity();

    if(45.0 == wrapped)
        return 1.0;

    if(135.0 == wrapped)
        return -1.0;

    return std::tan(wrapped * Pi / 180.0);
}

f64 RetroFuturaGUI::Math::Cotangent(const f64 degrees)
{
    const f64 wrapped { std::fmod(wrapDegrees(degrees), 180.0) };

    if(0.0 == wrapped)
        return std::numeric_limits<f64>::infinity();

    if(90.0 == wrapped)
        return 0.0;

    if(45.0 == wrapped)
        return 1.0;

    if(135.0 == wrapped)
        return -1.0;

    return 1.0 / std::tan(wrapped * Pi / 180.0);
}

f64 RetroFuturaGUI::Math::ArcSine(const f64 value)
{
    return std::asin(value) * 180.0 / Pi;
}

f64 RetroFuturaGUI::Math::ArcCosine(const f64 value)
{
    return std::acos(value) * 180.0 / Pi;
}

f64 RetroFuturaGUI::Math::ArcTangent(const f64 value)
{
    return std::atan(value) * 180.0 / Pi;
}

f64 RetroFuturaGUI::Math::ArcTangent(const f64 y, const f64 x)
{
    return std::atan2(y, x) * 180.0 / Pi;
}

f64 RetroFuturaGUI::Math::Absolute(const f64 value)
{
    return std::abs(value);
}

f64 RetroFuturaGUI::Math::Minimum(const f64 first, const f64 second)
{
    return (std::min)(first, second);
}

f64 RetroFuturaGUI::Math::Maximum(const f64 first, const f64 second)
{
    return (std::max)(first, second);
}

f64 RetroFuturaGUI::Math::Clamp(const f64 value, const f64 low, const f64 high)
{
    return (std::max)(low, (std::min)(value, high));
}

f64 RetroFuturaGUI::Math::Interpolate(const f64 from, const f64 to, const f64 amount)
{
    return from + (to - from) * amount;
}

f64 RetroFuturaGUI::Math::Floor(const f64 value)
{
    return std::floor(value);
}

f64 RetroFuturaGUI::Math::FractionalPart(const f64 value)
{
    return value - std::floor(value);
}

f64 RetroFuturaGUI::Math::SquareRoot(const f64 value)
{
    return std::sqrt(value);
}

f64 RetroFuturaGUI::Math::Power(const f64 base, const f64 exponent)
{
    return std::pow(base, exponent);
}

f64 RetroFuturaGUI::Math::Exponential(const f64 value)
{
    return std::exp(value);
}

f64 RetroFuturaGUI::Math::Logarithm(const f64 value)
{
    return std::log(value);
}

f64 RetroFuturaGUI::Math::Logarithm(const f64 value, const f64 base)
{
    return std::log(value) / std::log(base);
}

f64 RetroFuturaGUI::Math::CurrentTime()
{
    return _frameTime;
}

void RetroFuturaGUI::Math::startFrame()
{
    _frameTime = std::chrono::duration<f64, std::milli>(std::chrono::steady_clock::now() - _startTime).count();
}