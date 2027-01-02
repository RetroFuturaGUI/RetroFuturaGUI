/* One sound AudioMixer plays. The mixer's thread takes its samples while the app starts, stops and seeks it, so the app holds
   AudioMixer::Lock around every call, apart from Open. It uses nothing of the console itself, so it can be tested on a computer
*/
#pragma once
#include "IByteSource.hpp"
#include "Mp3Reader.hpp"
#include "SampleConverter.hpp"
#include "config.hpp"
#include <array>
#include <span>

namespace RetroFuturaGUI
{
    class MixedSound final
    {
    public:
        static constexpr u32
            _SampleRate { 48'000 }, //what the console plays
            _ChannelCount { SampleConverter::_ChannelCount };
        static constexpr uSize
            _MaxMixedCount { 512 }, //samples of one Mix
            _MaxMonoCount { 2048 }; //kept for TakeMono, as many as the spectrum looks at

        MixedSound() = default;
        MixedSound(const MixedSound&) = delete;
        MixedSound(MixedSound&&) = delete;
        MixedSound& operator=(const MixedSound&) = delete;
        MixedSound& operator=(MixedSound&&) = delete;
        ~MixedSound() = default;

        /// @brief Opens an MP3, at its start and not playing. It may read from the disc, so call it without the lock, after Close. Mix
        ///        leaves a closed sound's file alone
        /// @param source Has to stay until Close
        bool Open(IByteSource& source);
        void Close();

        /// @brief Plays from where it is, or from the start when it was at its end
        void Play();
        void Pause();
        bool IsPlaying() const;
        bool HasEnded() const;
        bool Seek(const u64 milliseconds);
        bool SetLoop(const bool isLooping, const u64 startSample, const u64 endSample);

        /// @brief Sets how fast it plays. 1 is as recorded, 8 the most
        void SetSpeed(const f32 speed);

        /// @brief Sets how loud it is. It stays for the next file
        void SetVolume(const f32 volume);
        u64 GetPosition() const; //in milliseconds
        u64 GetDuration() const; //in milliseconds
        uSize GetBytesPerSecond() const;

        /// @brief How loud a channel is, from 0 to about 1, whatever the volume. It falls slowly
        f32 GetLevel(const uSize channel) const;

        /// @brief Hands over what it played since the last call as one channel for the spectrum
        /// @param samples Takes at most _MaxMonoCount. The newest ones when it is smaller than that
        /// @return How many there were
        uSize TakeMono(std::span<f32> samples);

        /// @brief Adds its next samples to those of the other sounds. Silence while it has none
        /// @param mix Left, right, left, right. At most _MaxMixedCount of both
        /// @return false when it was silent and mix stayed as it is
        bool Mix(std::span<f32> mix);

        /// @brief Adds how it falls silent from where it is now, for when Mix isn't called anymore. It may still be playing
        void FadeOut(std::span<f32> mix);

    private:
        static constexpr f32
            _maxSpeed { 8.0f }, //decoding for more would leave the app too little time
            _levelDecay { 0.84f }, //each Mix. As fast as on the computer
            _jumpDecay { 0.985f }, //each sample, so a jump is gone after about 5 milliseconds
            _silence { 1.0e-5f };

        Mp3Reader _reader {};
        SampleConverter _converter {};
        IByteSource* _source { nullptr }; //empty while closed
        f32
            _volume { 1.0f },
            _mixedVolume { 1.0f }; //what the last sample had. It moves to _volume within one Mix
        std::array<f32, _ChannelCount>
            _levels {},
            _lastSamples {},
            _jumps {}; //what is added to the samples, so they go on where the last one was. Falls to 0
        std::array<f32, _MaxMonoCount> _mono {}; //the newest samples as one channel in a ring
        uSize
            _monoIndex { 0 }, //where the next one goes
            _monoCount { 0 }; //not taken yet
        bool
            _isPlaying { false },
            _isWaiting { false }, //until enough of the file is there
            _hasEnded { false },
            _hasJumped { true }; //the next sample doesn't follow the last one

        /// @brief Takes the next samples out of the file
        /// @return How many there were
        uSize take(std::span<f32> samples);
        void measure(std::span<const f32> samples);
        void keepMono(std::span<const f32> samples);
        bool isSilent() const;
        u64 getMilliseconds(const u64 sample) const;
    };
}