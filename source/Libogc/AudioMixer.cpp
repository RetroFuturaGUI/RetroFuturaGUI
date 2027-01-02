#include "AudioMixer.hpp"
#include <algorithm>
#include <cstdlib>
#include <gccore.h>

bool RetroFuturaGUI::AudioMixer::Add(MixedSound& sound)
{
    const std::lock_guard lock { _mutex };

    if(std::ranges::contains(_sounds, &sound))
        return true;

    if(!turnOn())
        return false;

    _sounds.push_back(&sound);
    return true;
}

void RetroFuturaGUI::AudioMixer::Remove(MixedSound& sound)
{
    const std::lock_guard lock { _mutex };

    if(0 == std::erase(_sounds, &sound))
        return;

    sound.FadeOut(_endings);
    _hasEndings = true;
}

std::unique_lock<std::mutex> RetroFuturaGUI::AudioMixer::Lock()
{
    return std::unique_lock { _mutex };
}

bool RetroFuturaGUI::AudioMixer::turnOn()
{
    if(_isOn)
        return true;

    if(LWP_SEM_NULL == _wake && 0 != LWP_SemInit(&_wake, 0, _bufferCount))
        return false;

    lwp_t thread { LWP_THREAD_NULL };

    if(0 != LWP_CreateThread(&thread, &AudioMixer::run, nullptr, nullptr, _stackSize, _threadPriority))
        return false;

    AUDIO_Init(nullptr);
    AUDIO_SetDSPSampleRate(AI_SAMPLERATE_48KHZ);
    AUDIO_RegisterDMACallback(&AudioMixer::giveBuffer);
    DCFlushRange(&_silence, sizeof(Buffer));
    AUDIO_InitDMA(reinterpret_cast<u32>(&_silence), sizeof(Buffer));
    AUDIO_StartDMA();
    std::atexit(&AUDIO_StopDMA); //else the console would repeat the last buffer after the app
    _isOn = true;
    return true;
}

void RetroFuturaGUI::AudioMixer::giveBuffer()
{
    const u32 startedCount { _startedCount };
    const bool isReady { startedCount != _mixedCount };
    AUDIO_InitDMA(reinterpret_cast<u32>(isReady ? &_buffers[startedCount % _bufferCount] : &_silence), sizeof(Buffer));

    if(isReady)
        _startedCount = startedCount + 1;

    LWP_SemPost(_wake);
}

void* RetroFuturaGUI::AudioMixer::run(void*)
{
    while(true)
    {
        LWP_SemWait(_wake);

        while(mixBuffer()) {}
    }
}

i16 RetroFuturaGUI::AudioMixer::toInteger(const f32 sample)
{
    //Rounded by hand, since the console's own way is slow
    const f32 scaled { std::clamp(sample * 32768.0f, -32768.0f, 32767.0f) };
    return static_cast<i16>(static_cast<i32>(scaled + (0.0f > scaled ? -0.5f : 0.5f)));
}

bool RetroFuturaGUI::AudioMixer::mixBuffer()
{
    const std::lock_guard lock { _mutex };

    const u32 mixedCount { _mixedCount };

    if(_bufferCount - _heldBufferCount <= mixedCount - _startedCount)
        return false;

    Mix mix { _endings };
    bool hasSamples { _hasEndings };

    for(MixedSound* sound : _sounds)
    {
        if(!sound)
            continue;

        hasSamples |= sound->Mix(mix);
    }

    if(!hasSamples)
        return false;

    if(_hasEndings)
        _endings.fill(0.0f);

    _hasEndings = false;
    Buffer& buffer { _buffers[mixedCount % _bufferCount] };

    for(uSize index { 0 }; index < mix.size(); index += MixedSound::_ChannelCount)
    {
        buffer._Samples[index] = toInteger(mix[index + 1]);
        buffer._Samples[index + 1] = toInteger(mix[index]);
    }

    DCFlushRange(&buffer, sizeof(Buffer));
    _mixedCount = mixedCount + 1;
    return true;
}