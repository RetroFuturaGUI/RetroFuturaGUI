#include "FourierTransform.hpp"

RetroFuturaGUI::FourierTransform::~FourierTransform()
{
    Uninit();
}

bool RetroFuturaGUI::FourierTransform::Init(const uSize sampleCount)
{
    Uninit();

    if(!isValidCount(sampleCount))
        return false;

    const f32 scale { 1.0f };

    if(0 > av_tx_init(&_context, &_function, AV_TX_FLOAT_RDFT, 0, static_cast<i32>(sampleCount), &scale, AV_TX_UNALIGNED))
        return false;

    _sampleCount = sampleCount;
    return true;
}

void RetroFuturaGUI::FourierTransform::Uninit()
{
    av_tx_uninit(&_context);
    _function = nullptr;
    _sampleCount = 0;
}

void RetroFuturaGUI::FourierTransform::Transform(std::span<const f32> samples, std::span<std::complex<f32>> bins)
{
    if(!_context)
        return;

    if(!_function)
        return;

    if(samples.size() != _sampleCount || bins.size() != _sampleCount / 2 + 1)
        return;

    //FFmpeg only reads the samples, but its function takes them without const
    _function(_context, bins.data(), const_cast<f32*>(samples.data()), sizeof(f32));
}