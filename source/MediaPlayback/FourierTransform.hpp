/* Splits samples into the frequencies they are made of for AudioSpectrum. FFmpeg does it on computers and phones since GameCube
   and Wii have no FFmpeg. FourierTransformLibogc.cpp does it by itself. That file uses nothing of the console, so it can be tested on a
   computer
*/
#pragma once
#include "config.hpp"
#include <bit>
#include <complex>
#include <span>
#include <vector>

#if RETROFUTURAGUI_MEDIA
extern "C"
{
    #include <libavutil/tx.h>
}
#endif

namespace RetroFuturaGUI
{
    class FourierTransform final
    {
    public:
        FourierTransform() = default;
        FourierTransform(const FourierTransform&) = delete;
        FourierTransform(FourierTransform&&) = delete;
        FourierTransform& operator=(const FourierTransform&) = delete;
        FourierTransform& operator=(FourierTransform&&) = delete;
        ~FourierTransform();

        /// @brief Prepares it for sampleCount samples at a time
        /// @param sampleCount A power of two, from 4 to 65536
        bool Init(const uSize sampleCount);

        /// @brief Frees what Init made (idempotent!)
        void Uninit();
        bool IsReady() const { return 0 < _sampleCount; }

        /// @brief Works out how strong each frequency is. Does nothing when a span has another size
        /// @param samples As many as Init was told
        /// @param bins Half as many and one more from 0 Hz to half the sample rate. Not divided by the number of samples
        void Transform(std::span<const f32> samples, std::span<std::complex<f32>> bins);

    private:
        static constexpr uSize
            _minSampleCount { 4 },
            _maxSampleCount { 65'536 };

        static constexpr bool isValidCount(const uSize sampleCount)
        {
            return _minSampleCount <= sampleCount && _maxSampleCount >= sampleCount && std::has_single_bit(sampleCount);
        }

#if RETROFUTURAGUI_MEDIA
        AVTXContext* _context { nullptr };
        av_tx_fn _function { nullptr };
#else
        std::vector<std::complex<f32>> _turns {}; //half a circle in steps of one sample
        std::vector<u16> _places {}; //where each pair of samples goes before the first round
#endif
        uSize _sampleCount { 0 }; //0 until Init
    };
}