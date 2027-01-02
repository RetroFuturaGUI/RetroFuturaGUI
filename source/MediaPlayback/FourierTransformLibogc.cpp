#include "FourierTransform.hpp"
#include <cmath>
#include <numbers>

RetroFuturaGUI::FourierTransform::~FourierTransform() = default;

bool RetroFuturaGUI::FourierTransform::Init(const uSize sampleCount)
{
    Uninit();

    if(!isValidCount(sampleCount))
        return false;

    const uSize
        pairCount { sampleCount / 2 },
        highestBit { pairCount / 2 };

    _turns.resize(pairCount);
    _places.resize(pairCount);

    for(uSize index { 0 }; index < pairCount; ++index)
    {
        const f64 angle { -2.0 * std::numbers::pi * static_cast<f64>(index) / static_cast<f64>(sampleCount) };
        _turns[index] = std::complex<f32> { static_cast<f32>(std::cos(angle)), static_cast<f32>(std::sin(angle)) };

        //The bits of its index in reverse.
        _places[index] = static_cast<u16>(_places[index / 2] / 2 + (0 == index % 2 ? 0 : highestBit));
    }

    _sampleCount = sampleCount;
    return true;
}

void RetroFuturaGUI::FourierTransform::Uninit()
{
    _turns = {};
    _places = {};
    _sampleCount = 0;
}

void RetroFuturaGUI::FourierTransform::Transform(std::span<const f32> samples, std::span<std::complex<f32>> bins)
{
    if(!IsReady())
        return;

    if(samples.size() != _sampleCount || bins.size() != _sampleCount / 2 + 1)
        return;

    const uSize pairCount { _sampleCount / 2 };

    //Two samples go in as one complex number, which halves the work. They are taken apart again at the end
    for(uSize index { 0 }; index < pairCount; ++index)
        bins[_places[index]] = std::complex<f32> { samples[index * 2], samples[index * 2 + 1] };

    //The numbers are multiplied by hand, as std::complex checks each product for infinity
    for(uSize half { 1 }; half < pairCount; half *= 2)
    {
        const uSize turnStep { pairCount / half };

        for(uSize start { 0 }; start < pairCount; start += half * 2)
        {
            for(uSize index { 0 }; index < half; ++index)
            {
                std::complex<f32>
                    &first { bins[start + index] },
                    &second { bins[start + index + half] };
                const std::complex<f32> turn { _turns[index * turnStep] };
                const f32
                    firstReal { first.real() },
                    firstImaginary { first.imag() },
                    turnedReal { second.real() * turn.real() - second.imag() * turn.imag() },
                    turnedImaginary { second.real() * turn.imag() + second.imag() * turn.real() };

                first = std::complex<f32> { firstReal + turnedReal, firstImaginary + turnedImaginary };
                second = std::complex<f32> { firstReal - turnedReal, firstImaginary - turnedImaginary };
            }
        }
    }

    const std::complex<f32> lowest { bins[0] };
    bins[0] = std::complex<f32> { lowest.real() + lowest.imag(), 0.0f };
    bins[pairCount] = std::complex<f32> { lowest.real() - lowest.imag(), 0.0f };

    //The two frequencies as far from the middle as each other come from the same two numbers
    for(uSize index { 1 }; index <= pairCount / 2; ++index)
    {
        std::complex<f32>
            &low { bins[index] },
            &high { bins[pairCount - index] };
        const std::complex<f32> turn { _turns[index] };
        const f32
            evenReal { (low.real() + high.real()) * 0.5f },
            evenImaginary { (low.imag() - high.imag()) * 0.5f },
            oddReal { (low.imag() + high.imag()) * 0.5f },
            oddImaginary { (high.real() - low.real()) * 0.5f },
            turnedReal { oddReal * turn.real() - oddImaginary * turn.imag() },
            turnedImaginary { oddReal * turn.imag() + oddImaginary * turn.real() };

        low = std::complex<f32> { evenReal + turnedReal, evenImaginary + turnedImaginary };
        high = std::complex<f32> { evenReal - turnedReal, turnedImaginary - evenImaginary };
    }
}