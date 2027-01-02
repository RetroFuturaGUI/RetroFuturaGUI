#include "MixedSound.hpp"
#include <algorithm>
#include <cmath>

bool RetroFuturaGUI::MixedSound::Open(IByteSource& source)
{
    if(_source)
        return false;

    if(!_reader.Open(source))
        return false;

    _converter.Reset();
    _isPlaying = false;
    _hasEnded = false;
    _isWaiting = true;
    _hasJumped = true;
    _source = &source;
    SetSpeed(1.0f);
    return true;
}

void RetroFuturaGUI::MixedSound::Close()
{
    _reader.Close();
    _source = nullptr;
    _isPlaying = false;
    _hasEnded = false;
}

void RetroFuturaGUI::MixedSound::Play()
{
    if(!_source)
        return;

    if(_hasEnded)
        Seek(0);

    _isPlaying = true;
}

void RetroFuturaGUI::MixedSound::Pause()
{
    _isPlaying = false;
}

bool RetroFuturaGUI::MixedSound::IsPlaying() const
{
    return _isPlaying;
}

bool RetroFuturaGUI::MixedSound::HasEnded() const
{
    return _hasEnded;
}

bool RetroFuturaGUI::MixedSound::Seek(const u64 milliseconds)
{
    if(!_source)
        return false;

    if(!_reader.Seek(milliseconds * _reader.GetSampleRate() / 1000))
        return false;

    _converter.Reset();
    _hasEnded = false;
    _isWaiting = true;
    _hasJumped = true;
    return true;
}

bool RetroFuturaGUI::MixedSound::SetLoop(const bool isLooping, const u64 startSample, const u64 endSample)
{
    if(!_source)
        return false;

    return _reader.SetLoop(isLooping, startSample, endSample);
}

void RetroFuturaGUI::MixedSound::SetSpeed(const f32 speed)
{
    if(!_source)
        return;

    if(!(0.0f < speed)) //neither a number that is none
        return;

    _converter.SetStep(static_cast<f64>(std::min(speed, _maxSpeed)) * _reader.GetSampleRate() / _SampleRate);
}

void RetroFuturaGUI::MixedSound::SetVolume(const f32 volume)
{
    _volume = 0.0f < volume ? volume : 0.0f;
}

u64 RetroFuturaGUI::MixedSound::GetPosition() const
{
    return getMilliseconds(_reader.GetPosition());
}

u64 RetroFuturaGUI::MixedSound::GetDuration() const
{
    return getMilliseconds(_reader.GetSampleCount());
}

uSize RetroFuturaGUI::MixedSound::GetBytesPerSecond() const
{
    return _reader.GetBytesPerSecond();
}

f32 RetroFuturaGUI::MixedSound::GetLevel(const uSize channel) const
{
    if(_ChannelCount <= channel)
        return 0.0f;

    return _levels[channel];
}

bool RetroFuturaGUI::MixedSound::Mix(std::span<f32> mix)
{
    std::array<f32, _MaxMixedCount * _ChannelCount> memory {};
    const std::span<f32> samples { std::span<f32>(memory).first(std::min(mix.size(), memory.size())) };
    const uSize
        sampleCount { samples.size() / _ChannelCount },
        takenCount { take(samples) };

    if(0 == sampleCount)
        return false;

    measure(samples);

    if(0 == takenCount && isSilent())
    {
        _mixedVolume = _volume;
        _hasJumped = true;
        return false;
    }

    keepMono(samples);
    const f32 volumeStep { (_volume - _mixedVolume) / static_cast<f32>(sampleCount) };

    for(uSize index { 0 }; index < sampleCount; ++index)
    {
        const bool isJump { index == takenCount || (0 == index && _hasJumped) };
        _mixedVolume += volumeStep;

        for(uSize channel { 0 }; channel < _ChannelCount; ++channel)
        {
            const f32 sample { samples[index * _ChannelCount + channel] * _mixedVolume };

            //Starting, pausing and seeking would click
            _jumps[channel] = isJump ? _lastSamples[channel] - sample : _jumps[channel] * _jumpDecay;

            if(_silence > std::abs(_jumps[channel]))
                _jumps[channel] = 0.0f;

            _lastSamples[channel] = sample + _jumps[channel];
            mix[index * _ChannelCount + channel] += _lastSamples[channel];
        }
    }

    _mixedVolume = _volume;
    _hasJumped = takenCount < sampleCount;
    return true;
}

void RetroFuturaGUI::MixedSound::FadeOut(std::span<f32> mix)
{
    const bool isPlaying { _isPlaying };
    _isPlaying = false;
    Mix(mix);
    _isPlaying = isPlaying;
}

uSize RetroFuturaGUI::MixedSound::take(std::span<f32> samples)
{
    if(!_source)
        return 0;

    if(!_isPlaying)
        return 0;

    if(_isWaiting && !_source->IsReady())
        return 0;

    const uSize takenCount { _converter.Convert(_reader, samples) };
    _isWaiting = takenCount < samples.size() / _ChannelCount;

    if(_converter.HasEnded())
    {
        _isPlaying = false;
        _hasEnded = true;
    }

    return takenCount;
}

void RetroFuturaGUI::MixedSound::measure(std::span<const f32> samples)
{
    std::array<f32, _ChannelCount> sums {};

    for(uSize index { 0 }; index < samples.size(); ++index)
        sums[index % _ChannelCount] += samples[index] * samples[index];

    for(uSize channel { 0 }; channel < _ChannelCount; ++channel)
        _levels[channel] = std::max(std::sqrt(sums[channel] * _ChannelCount / static_cast<f32>(samples.size())), _levels[channel] * _levelDecay);
}

void RetroFuturaGUI::MixedSound::keepMono(std::span<const f32> samples)
{
    for(uSize index { 0 }; index < samples.size(); index += _ChannelCount)
    {
        _mono[_monoIndex] = (samples[index] + samples[index + 1]) * 0.5f;
        _monoIndex = (_monoIndex + 1) % _MaxMonoCount;
    }

    _monoCount = std::min(_monoCount + samples.size() / _ChannelCount, _MaxMonoCount);
}

uSize RetroFuturaGUI::MixedSound::TakeMono(std::span<f32> samples)
{
    const uSize count { std::min(_monoCount, samples.size()) };

    for(uSize index { 0 }; index < count; ++index)
        samples[index] = _mono[(_monoIndex + _MaxMonoCount - count + index) % _MaxMonoCount];

    _monoCount = 0;
    return count;
}

bool RetroFuturaGUI::MixedSound::isSilent() const
{
    return std::ranges::all_of(_lastSamples, [](const f32 sample) { return 0.0f == sample; });
}

u64 RetroFuturaGUI::MixedSound::getMilliseconds(const u64 sample) const
{
    const u32 sampleRate { _reader.GetSampleRate() };
    return 0 == sampleRate ? 0 : sample * 1000 / sampleRate;
}