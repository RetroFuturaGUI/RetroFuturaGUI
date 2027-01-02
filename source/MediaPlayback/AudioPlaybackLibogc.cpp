#include "AudioPlayback.hpp"
#include "AudioMixer.hpp"
#include <array>

bool RetroFuturaGUI::AudioPlayback::InitDevice()
{
    if(_initialized)
        return true;

    if(!AudioMixer::Add(_sound))
        return false;

    _spectrum.Init(MixedSound::_SampleRate);
    _initialized = true;
    return true;
}

void RetroFuturaGUI::AudioPlayback::UninitDevice()
{
    if(!_initialized)
        return;

    unloadSound();
    AudioMixer::Remove(_sound);
    _spectrum.Uninit();
    _initialized = false;
}

bool RetroFuturaGUI::AudioPlayback::StartDevice()
{
    if(!_initialized)
        return false;

    return AudioMixer::Add(_sound);
}

bool RetroFuturaGUI::AudioPlayback::StopDevice()
{
    if(!_initialized)
        return false;

    AudioMixer::Remove(_sound);
    return true;
}

bool RetroFuturaGUI::AudioPlayback::OpenAudioFile(std::string_view file, const HcaKey& key)
{
    if(!_initialized && !InitDevice())
        return false;

    unloadSound();
    _closedFilePath.clear();
    _fileKey = key;
    _loop.reset();

    if(!_stream.Open(file))
        return false;

    //Reading ahead starts where the music does, which the sound finds first
    if(!_sound.Open(_stream) || !_stream.StartBuffering(_sound.GetBytesPerSecond()))
    {
        const auto lock { AudioMixer::Lock() };
        _sound.Close();
        _stream.Close();
        return false;
    }

    _soundLoaded = true;
    _filePath = file;
    applyLoop();
    return true;
}

void RetroFuturaGUI::AudioPlayback::unloadSound()
{
    if(!_soundLoaded)
        return;

    const auto lock { AudioMixer::Lock() };
    _sound.Close();
    _stream.Close();
    _soundLoaded = false;
}

void RetroFuturaGUI::AudioPlayback::applyLoop()
{
    if(!_soundLoaded)
        return;

    const AudioLoop loop { _loop.value_or(AudioLoop {}) }; //none from 0 to the end of the file
    const auto lock { AudioMixer::Lock() };
    _sound.SetLoop(_isLooping, loop._StartSample, loop._EndSample);
}

bool RetroFuturaGUI::AudioPlayback::SetLoopPoints(const u64 startSample, const u64 endSample)
{
    if(!_soundLoaded)
        return false;

    const auto lock { AudioMixer::Lock() };

    if(!_sound.SetLoop(_isLooping, startSample, endSample))
        return false;

    _loop = AudioLoop { ._StartSample = startSample, ._EndSample = endSample, ._Source = "SetLoopPoints" };
    return true;
}

uSize RetroFuturaGUI::AudioPlayback::GetSubsongCount() const
{
    return _soundLoaded ? 1 : 0;
}

bool RetroFuturaGUI::AudioPlayback::SelectSubsong(const i32)
{
    return false; //only tracker modules have them
}

bool RetroFuturaGUI::AudioPlayback::startSound()
{
    const auto lock { AudioMixer::Lock() };
    _sound.Play();
    return true;
}

void RetroFuturaGUI::AudioPlayback::StopPlaying()
{
    if(!_soundLoaded)
        return;

    const auto lock { AudioMixer::Lock() };
    _sound.Pause();
    _sound.Seek(0);
}

void RetroFuturaGUI::AudioPlayback::PausePlaying()
{
    if(!_soundLoaded)
        return;

    const auto lock { AudioMixer::Lock() };
    _sound.Pause();
}

bool RetroFuturaGUI::AudioPlayback::isAtEnd() const
{
    if(!_soundLoaded)
        return false;

    const auto lock { AudioMixer::Lock() };
    return _sound.HasEnded();
}

bool RetroFuturaGUI::AudioPlayback::IsPlaying() const
{
    if(!_soundLoaded)
        return false;

    const auto lock { AudioMixer::Lock() };
    return _sound.IsPlaying();
}

u32 RetroFuturaGUI::AudioPlayback::GetPosition() const
{
    if(!_soundLoaded)
        return 0;

    const auto lock { AudioMixer::Lock() };
    return static_cast<u32>(_sound.GetPosition());
}

u32 RetroFuturaGUI::AudioPlayback::GetDuration() const
{
    if(!_soundLoaded)
        return 0;

    const auto lock { AudioMixer::Lock() };
    return static_cast<u32>(_sound.GetDuration());
}

void RetroFuturaGUI::AudioPlayback::Seek(const u32 position)
{
    if(!_soundLoaded)
        return;

    const auto lock { AudioMixer::Lock() };
    _sound.Seek(position);
}

bool RetroFuturaGUI::AudioPlayback::SetVolume(const f32 volume)
{
    if(!_initialized)
        return false;

    const auto lock { AudioMixer::Lock() };
    _sound.SetVolume(volume);
    return true;
}

void RetroFuturaGUI::AudioPlayback::SetPlaybackSpeed(const f32 factor)
{
    if(!_soundLoaded)
        return;

    const auto lock { AudioMixer::Lock() };
    _sound.SetSpeed(factor);
}

f32 RetroFuturaGUI::AudioPlayback::GetChannelVolume(const uSize channel) const
{
    if(!_initialized)
        return 0.0f;

    const auto lock { AudioMixer::Lock() };
    return _sound.GetLevel(channel);
}

u32 RetroFuturaGUI::AudioPlayback::GetChannelCount() const
{
    return _initialized ? MixedSound::_ChannelCount : 0;
}

void RetroFuturaGUI::AudioPlayback::UpdateFrequencyBands()
{
    if(!_initialized)
        return;

    std::array<f32, MixedSound::_MaxMonoCount> samples {};
    uSize sampleCount { 0 };

    //The spectrum is worked out without the lock, as the mixer would have to wait for it
    {
        const auto lock { AudioMixer::Lock() };
        sampleCount = _sound.TakeMono(samples);
    }

    _spectrum.AddSamples(std::span<const f32>(samples).first(sampleCount));
    _spectrum.Update();
    advanceHistory();
}