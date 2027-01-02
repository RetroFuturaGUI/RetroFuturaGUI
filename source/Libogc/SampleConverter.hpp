/* Brings an MP3's samples to the rate the console plays, and plays them faster or slower. Each new sample is made of the eight
   around its place, so it sounds cleaner than a straight line between two. It uses nothing of the console
*/
#pragma once
#include "Mp3Reader.hpp"
#include "config.hpp"
#include <array>
#include <span>

namespace RetroFuturaGUI
{
    class SampleConverter final
    {
    public:
        static constexpr u32 _ChannelCount { 2 }; //what comes out. Mono goes to both

        SampleConverter();

        /// @brief Forgets the samples it has read, as after going to another place in the file
        void Reset();

        /// @brief Sets how many samples of the file one sample that comes out takes
        void SetStep(const f64 step);

        /// @brief Makes the next samples. Left, right, left, right, from -1 to 1
        /// @return How many it made. Fewer than there is room for at the file's end (HasEnded), or while the reader waits for bytes
        uSize Convert(Mp3Reader& reader, std::span<f32> samples);

        /// @brief Whether everything up to the file's end came out
        bool HasEnded() const;

    private:
        static constexpr uSize
            _usedCount { 8 }, //samples one new sample is made of
            _usedBefore { 3 }, //of them in front of its place
            _readCount { 256 };
        static constexpr u32
            _fractionBits { 32 },
            _stepBits { 7 }, //of them, which choose the weights. Those below mix them with the next ones
            _mixBits { _fractionBits - _stepBits };
        static constexpr uSize _stepCount { uSize { 1 } << _stepBits }; //places between two samples the weights are worked out for
        static constexpr u64 _one { u64 { 1 } << _fractionBits };

        std::array<std::array<f32, _usedCount>, _stepCount + 1> _weights {};
        std::array<f32, (_usedCount + _readCount) * _ChannelCount> _samples {}; //those read but not used up yet
        uSize _sampleCount { 0 };
        u64
            _position { 0 }, //in _samples, of the first one the next new sample is made of. In 2^32ths
            _step { _one };
        f64 _weightsCutoff { 0.0 };
        bool
            _isPadded { false }, //silence follows the last sample
            _hasEnded { false };

        /// @param cutoff The highest frequency to keep. 1 for all of them
        void computeWeights(const f64 cutoff);

        /// @brief Reads more samples behind those still needed
        /// @return false when there are none right now
        bool read(Mp3Reader& reader);
    };
}