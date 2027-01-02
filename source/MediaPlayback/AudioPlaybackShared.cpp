#include "AudioPlayback.hpp"
#include <algorithm>
#include <cmath>

RetroFuturaGUI::AudioPlayback::AudioPlayback()
{
    _playbacks.push_back(this);
}

RetroFuturaGUI::AudioPlayback::~AudioPlayback()
{
    std::erase(_playbacks, this);
    UninitDevice();
}

void RetroFuturaGUI::AudioPlayback::UpdateAll()
{
    for(AudioPlayback* playback : _playbacks)
    {
        if(!playback)
            continue;

        playback->UpdateFrequencyBands();
        playback->followPlayback();
    }
}

void RetroFuturaGUI::AudioPlayback::SetPlaybackChannels(const u32 channels)
{
    _channels = channels;
}

void RetroFuturaGUI::AudioPlayback::SetSampleRate(const u32 sampleRate)
{
    _sampleRate = sampleRate;
}

bool RetroFuturaGUI::AudioPlayback::OpenAudioFile(std::string_view filePath)
{
    return OpenAudioFile(filePath, HcaKey {});
}

void RetroFuturaGUI::AudioPlayback::SetLooping(const bool isLooping)
{
    _isLooping = isLooping;
    applyLoop();
}

bool RetroFuturaGUI::AudioPlayback::IsLooping() const
{
    return _isLooping;
}

std::optional<RetroFuturaGUI::AudioLoop> RetroFuturaGUI::AudioPlayback::GetLoopPoints() const
{
    return _loop;
}

bool RetroFuturaGUI::AudioPlayback::StartPlaying()
{
    if(!_soundLoaded && !_closedFilePath.empty())
    {
        const std::string file { _closedFilePath };
        const HcaKey key { _fileKey };
        OpenAudioFile(file, key);
    }

    return _soundLoaded && startSound();
}

void RetroFuturaGUI::AudioPlayback::PlayOrPause()
{
    if(IsPlaying())
    {
        PausePlaying();
        return;
    }

    StartPlaying();
}

void RetroFuturaGUI::AudioPlayback::CloseAudioFile()
{
    if(!_soundLoaded)
        return;

    const std::string file { _filePath };
    unloadSound();
    _closedFilePath = file;
}

bool RetroFuturaGUI::AudioPlayback::IsPaused() const
{
    if(!_soundLoaded || IsPlaying() || isAtEnd())
        return false;

    return 0 < GetPosition();
}

bool RetroFuturaGUI::AudioPlayback::IsStopped() const
{
    return !IsPlaying() && !IsPaused();
}

void RetroFuturaGUI::AudioPlayback::advanceHistory()
{
    const std::span<const f32> bands { _spectrum.GetBands() };

    if(bands.empty() || _history.size() < bands.size())
        return;

    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };

    if(now - _lastHistoryRow < _historyStep)
        return;

    _lastHistoryRow = now;
    std::copy_backward(_history.begin(), _history.end() - static_cast<std::ptrdiff_t>(bands.size()), _history.end());
    std::copy(bands.begin(), bands.end(), _history.begin());
}

std::span<const f32> RetroFuturaGUI::AudioPlayback::GetLevel() const
{
    return std::span<const f32>(&_level, 1);
}

void RetroFuturaGUI::AudioPlayback::followPlayback()
{
    //The loudest channel on the decibel scale, from the meter, which falls by itself
    f32 rms { 0.0f };

    for(uSize channel { 0 }; channel < GetChannelCount(); ++channel)
        rms = (std::max)(rms, GetChannelVolume(channel));

    _level = 0.0f < rms ? std::clamp(1.0f - 20.0f * std::log10(rms) / _levelFloorDecibels, 0.0f, 1.0f) : 0.0f;

    const bool isPlaying { IsPlaying() };

    if(isPlaying != _wasPlaying)
    {
        _wasPlaying = isPlaying;

        //It ended by itself when it stopped at its end, not paused, stopped or closed by a call
        if(!isPlaying && isAtEnd())
        {
            _onPlaybackFinishedAsync.EmitAsync();
            _onPlaybackFinished.Emit();
        }

        _onPlayingChangedAsync.EmitAsync(isPlaying);
        _onPlayingChanged.Emit(isPlaying);
    }

    if(!isPlaying)
        return;

    const u32 position { GetPosition() };

    if(position == _lastPosition)
        return;

    _lastPosition = position;
    _onPositionChangedAsync.EmitAsync(position);
    _onPositionChanged.Emit(position);
}

std::span<const f32> RetroFuturaGUI::AudioPlayback::GetFrequencyBands() const
{
    return _spectrum.GetBands();
}

void RetroFuturaGUI::AudioPlayback::SetFrequencyBandCount(const uSize bandCount)
{
    _spectrum.SetBandCount(bandCount);
    _history.assign(_historyLength * _spectrum.GetBands().size(), 0.0f);
}

void RetroFuturaGUI::AudioPlayback::SetFrequencyHistoryLength(const uSize rowCount)
{
    _historyLength = rowCount;
    _history.assign(_historyLength * _spectrum.GetBands().size(), 0.0f);
}

uSize RetroFuturaGUI::AudioPlayback::GetFrequencyHistoryLength() const
{
    return _historyLength;
}

void RetroFuturaGUI::AudioPlayback::SetFrequencyHistoryStep(const f32 seconds)
{
    _historyStep = std::chrono::duration<f32>((std::max)(seconds, 0.0f));
}

f32 RetroFuturaGUI::AudioPlayback::GetFrequencyHistoryStep() const
{
    return _historyStep.count();
}

RetroFuturaGUI::ValueGrid RetroFuturaGUI::AudioPlayback::GetFrequencyHistory() const
{
    return ValueGrid { ._Values = _history, ._ColumnCount = _spectrum.GetBands().size() };
}

void RetroFuturaGUI::AudioPlayback::Connect_OnPlayingChanged(const typename Signal<bool>::Slot& slot, const bool async)
{
    if(async)
        _onPlayingChangedAsync.Connect(slot);
    else
        _onPlayingChanged.Connect(slot);
}

void RetroFuturaGUI::AudioPlayback::Disconnect_OnPlayingChanged(const typename Signal<bool>::Slot& slot)
{
    _onPlayingChanged.Disconnect(slot);
    _onPlayingChangedAsync.Disconnect(slot);
}

void RetroFuturaGUI::AudioPlayback::Connect_OnPlaybackFinished(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onPlaybackFinishedAsync.Connect(slot);
    else
        _onPlaybackFinished.Connect(slot);
}

void RetroFuturaGUI::AudioPlayback::Disconnect_OnPlaybackFinished(const typename Signal<>::Slot& slot)
{
    _onPlaybackFinished.Disconnect(slot);
    _onPlaybackFinishedAsync.Disconnect(slot);
}

void RetroFuturaGUI::AudioPlayback::Connect_OnPositionChanged(const typename Signal<u32>::Slot& slot, const bool async)
{
    if(async)
        _onPositionChangedAsync.Connect(slot);
    else
        _onPositionChanged.Connect(slot);
}

void RetroFuturaGUI::AudioPlayback::Disconnect_OnPositionChanged(const typename Signal<u32>::Slot& slot)
{
    _onPositionChanged.Disconnect(slot);
    _onPositionChangedAsync.Disconnect(slot);
}