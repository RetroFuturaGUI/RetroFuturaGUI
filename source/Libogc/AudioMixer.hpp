/* Plays all sounds of the app together. A thread of its own mixes them a little ahead and the console fetches the result by itself.
   The console plays 48000 samples a second in two channels, whatever the files have
*/
#pragma once
#include "MixedSound.hpp"
#include "config.hpp"
#include <array>
#include <atomic>
#include <mutex>
#include <ogc/semaphore.h>
#include <vector>

namespace RetroFuturaGUI
{
    class AudioMixer final
    {
    public:
        AudioMixer() = delete;

        /// @brief Plays a sound along with the others from now on. The first one turns the audio on, which stays on. Adding it again changes nothing
        /// @param sound Has to stay where it is until Remove
        /// @return false when there is no memory left for the thread
        static bool Add(MixedSound& sound);

        /// @brief Leaves a sound out, which falls silent without a click. Removing it again changes nothing
        static void Remove(MixedSound& sound);

        /// @brief Keeps the thread away from the sounds while the app changes one. Keep it short, as it mixes nothing meanwhile
        [[nodiscard]] static std::unique_lock<std::mutex> Lock();

    private:
        static constexpr uSize
            _stackSize { 48 * 1024 }, //the decoder alone takes about 16 KB
            _bufferCount { 5 }, //about 50 milliseconds. A loop's jump takes up to 15
            _heldBufferCount { 2 }; //the one playing and the one after it
        static constexpr u32 _threadPriority { 100 }; //above all others, as what comes too late is heard

        using Mix = std::array<f32, MixedSound::_MaxMixedCount * MixedSound::_ChannelCount>; //left, right, left, right

        /// @brief What the console fetches. Right, left, right, left
        struct alignas(32) Buffer
        {
            std::array<i16, MixedSound::_MaxMixedCount * MixedSound::_ChannelCount> _Samples;
        };

        static inline std::array<Buffer, _bufferCount> _buffers {};
        static inline Buffer _silence {}; //played when no buffer is ready
        static inline std::atomic<u32>
            _mixedCount { 0 }, //buffers so far
            _startedCount { 0 }; //of them given to the console
        static inline std::mutex _mutex {}; //for the sounds
        static inline std::vector<MixedSound*> _sounds {};
        static inline Mix _endings {}; //how the sounds removed since the last buffer fall silent
        static inline sem_t _wake { LWP_SEM_NULL };
        static inline bool
            _hasEndings { false },
            _isOn { false };

        static bool turnOn();
        static void* run(void*);

        /// @brief Mixes the next buffer
        /// @return false when all are full, or there is nothing to play
        static bool mixBuffer();
        static i16 toInteger(const f32 sample);

        /// @brief Called by the console whenever it begins with a buffer. Interrupts everything, so it only gives it the next one
        static void giveBuffer();
    };
}