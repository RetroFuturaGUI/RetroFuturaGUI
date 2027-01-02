#include "SampleConverter.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

RetroFuturaGUI::SampleConverter::SampleConverter()
{
    computeWeights(1.0);
    Reset();
}

void RetroFuturaGUI::SampleConverter::Reset()
{
    //Silence in front, so the first new sample lies exactly on the file's first one
    std::ranges::fill(_samples, 0.0f);
    _sampleCount = _usedBefore;
    _position = 0;
    _isPadded = false;
    _hasEnded = false;
}

void RetroFuturaGUI::SampleConverter::SetStep(const f64 step)
{
    _step = std::max<u64>(static_cast<u64>(step * static_cast<f64>(_one)), 1);

    //Played faster, the highest notes would come out as wrong ones, so they are left out
    computeWeights(std::min(1.0, 1.0 / step));
}

uSize RetroFuturaGUI::SampleConverter::Convert(Mp3Reader& reader, std::span<f32> samples)
{
    const uSize wantedCount { samples.size() / _ChannelCount };
    constexpr f32 mixScale { 1.0f / static_cast<f32>(u32 { 1 } << _mixBits) };

    for(uSize index { 0 }; index < wantedCount; ++index)
    {
        while(static_cast<uSize>(_position >> _fractionBits) + _usedCount > _sampleCount)
        {
            if(!read(reader))
                return index;
        }

        const u32 place { static_cast<u32>(_position) };
        const f32
            *used { _samples.data() + static_cast<uSize>(_position >> _fractionBits) * _ChannelCount },
            *weights { _weights[place >> _mixBits].data() },
            *nextWeights { weights + _usedCount },
            fraction { static_cast<f32>(place & ((u32 { 1 } << _mixBits) - 1)) * mixScale };
        f32
            left { 0.0f },
            right { 0.0f };

        for(const f32* end { weights + _usedCount }; weights != end; ++weights, ++nextWeights, used += _ChannelCount)
        {
            const f32 weight { *weights + (*nextWeights - *weights) * fraction };
            left += used[0] * weight;
            right += used[1] * weight;
        }

        samples[index * _ChannelCount] = left;
        samples[index * _ChannelCount + 1] = right;
        _position += _step;
    }

    return wantedCount;
}

bool RetroFuturaGUI::SampleConverter::HasEnded() const
{
    return _hasEnded;
}

void RetroFuturaGUI::SampleConverter::computeWeights(const f64 cutoff)
{
    if(cutoff == _weightsCutoff)
        return;

    _weightsCutoff = cutoff;
    const auto wave
    {
        [](const f64 x)
        {
            return 1.0e-9 > std::abs(x) ? 1.0 : std::sin(std::numbers::pi * x) / (std::numbers::pi * x);
        }
    };

    for(uSize step { 0 }; step <= _stepCount; ++step)
    {
        const f64 fraction { static_cast<f64>(step) / static_cast<f64>(_stepCount) };
        std::array<f64, _usedCount> weights {};
        f64 sum { 0.0 };

        for(uSize index { 0 }; index < _usedCount; ++index)
        {
            const f64 distance { static_cast<f64>(index) - static_cast<f64>(_usedBefore) - fraction };
            weights[index] = wave(distance * cutoff) * wave(distance / static_cast<f64>(_usedCount / 2));
            sum += weights[index];
        }

        for(uSize index { 0 }; index < _usedCount; ++index)
            _weights[step][index] = static_cast<f32>(weights[index] / sum); //together 1, so nothing gets louder or quieter
    }
}

bool RetroFuturaGUI::SampleConverter::read(Mp3Reader& reader)
{
    const uSize channelCount { reader.GetChannelCount() };

    if(0 == channelCount)
        return false;

    //Those used up make room. Played fast, the next one needed can lie behind all that are there
    const uSize usedUpCount { std::min(static_cast<uSize>(_position >> _fractionBits), _sampleCount) };
    std::copy(_samples.begin() + static_cast<std::ptrdiff_t>(usedUpCount * _ChannelCount), _samples.begin() + static_cast<std::ptrdiff_t>(_sampleCount * _ChannelCount), _samples.begin());
    _sampleCount -= usedUpCount;
    _position -= static_cast<u64>(usedUpCount) << _fractionBits;

    std::array<i16, _readCount * _ChannelCount> decoded {};
    const uSize count { reader.Read(std::span<i16>(decoded).first(_readCount * channelCount)) };
    f32* samples { _samples.data() + _sampleCount * _ChannelCount };

    for(uSize index { 0 }; index < count; ++index)
    {
        const i16* sample { decoded.data() + index * channelCount };
        samples[index * _ChannelCount] = static_cast<f32>(sample[0]) / 32768.0f;
        samples[index * _ChannelCount + 1] = static_cast<f32>(sample[channelCount - 1]) / 32768.0f;
    }

    _sampleCount += count;

    if(0 < count)
        return true;

    if(!reader.HasEnded())
        return false;

    if(_isPadded)
    {
        _hasEnded = true;
        return false;
    }

    //Silence behind the last sample, which the last new ones are made of too
    const uSize paddingCount { _usedCount - _usedBefore - 1 };
    std::fill_n(samples, paddingCount * _ChannelCount, 0.0f);
    _sampleCount += paddingCount;
    _isPadded = true;
    return true;
}