#include "MediaSource.hpp"
#include <string>

RetroFuturaGUI::MediaSource::MediaSource(MediaSource&& other) noexcept
    : _formatContext(other._formatContext)
{
    other._formatContext = nullptr;
}

RetroFuturaGUI::MediaSource& RetroFuturaGUI::MediaSource::operator=(MediaSource&& other) noexcept
{
    if(this == &other)
        return *this;

    Close();

    _formatContext = other._formatContext;
    other._formatContext = nullptr;

    return *this;
}

i32 RetroFuturaGUI::MediaSource::FindBestStream(const AVMediaType type) const
{
    if(!_formatContext)
        return -1;

    const i32 index = av_find_best_stream(_formatContext, type, -1, -1, nullptr, 0);

    // av_find_best_stream reports failure as a negative AVERROR code; callers only need "none"
    return 0 <= index ? index : -1;
}

i32 RetroFuturaGUI::MediaSource::FindVideoStream() const
{
    for(uSize index { 0 }; index < GetStreamCount(); ++index)
    {
        const AVStream* stream { GetStream(static_cast<i32>(index)) };
        const bool isPicture { stream && stream->codecpar && AVMEDIA_TYPE_VIDEO == stream->codecpar->codec_type };

        if(isPicture && 0 == (stream->disposition & AV_DISPOSITION_ATTACHED_PIC))
            return static_cast<i32>(index);
    }

    return -1;
}

const AVStream* RetroFuturaGUI::MediaSource::GetStream(const i32 index) const
{
    if(!_formatContext)
        return nullptr;

    if(0 > index || static_cast<u32>(index) >= _formatContext->nb_streams)
        return nullptr;

    return _formatContext->streams[index];
}

u32 RetroFuturaGUI::MediaSource::GetStreamCount() const
{
    if(!_formatContext)
        return 0;

    return _formatContext->nb_streams;
}

RetroFuturaGUI::MediaSource::~MediaSource()
{
    Close();
}

bool RetroFuturaGUI::MediaSource::Open(std::string_view path)
{
    return Open(path, StreamProbing::Full);
}

bool RetroFuturaGUI::MediaSource::Open(std::string_view path, const StreamProbing probing)
{
    Close();

    const std::string filepath(path);

    if(0 > avformat_open_input(&_formatContext, filepath.c_str(), nullptr, nullptr))
        return false;

    if(!_formatContext)
        return false;

    if(StreamProbing::HeadersOnly == probing && hasHeaderInformation())
        return true;

    if(0 > avformat_find_stream_info(_formatContext, nullptr))
    {
        Close();
        return false;
    }

    return true;
}


bool RetroFuturaGUI::MediaSource::hasHeaderInformation() const
{
    if(!_formatContext)
        return false;

    // A container without a header (an MPEG program stream) finds its streams only by reading
    if(0 == _formatContext->nb_streams || 0 != (_formatContext->ctx_flags & AVFMTCTX_NOHEADER))
        return false;

    bool hasLength { 0 < _formatContext->duration && AV_NOPTS_VALUE != _formatContext->duration };

    for(uSize index { 0 }; index < _formatContext->nb_streams; ++index)
    {
        const AVStream* stream { _formatContext->streams[index] };

        if(!stream)
            return false;

        const AVCodecParameters* parameters { stream->codecpar };

        if(!parameters)
            return false;

        if(AV_CODEC_ID_NONE == parameters->codec_id)
            return false;

        hasLength = hasLength || 0 < stream->duration;

        // Cover art is one picture: no rate to know
        if(AVMEDIA_TYPE_VIDEO == parameters->codec_type && 0 == (stream->disposition & AV_DISPOSITION_ATTACHED_PIC))
        {
            const bool hasRate { (0 < stream->avg_frame_rate.num && 0 < stream->avg_frame_rate.den) || (0 < stream->r_frame_rate.num && 0 < stream->r_frame_rate.den) };

            if(0 >= parameters->width || 0 >= parameters->height || !hasRate)
                return false;
        }

        if(AVMEDIA_TYPE_AUDIO == parameters->codec_type && (0 >= parameters->sample_rate || 0 >= parameters->ch_layout.nb_channels))
            return false;
    }

    return hasLength;
}

void RetroFuturaGUI::MediaSource::Close()
{
    if(!_formatContext)
        return;

    avformat_close_input(&_formatContext);
}

i32 RetroFuturaGUI::MediaSource::ReadPacket(AVPacket* packet)
{
    if(!_formatContext)
        return AVERROR(EINVAL);

    if(!packet)
        return AVERROR(EINVAL);

    return av_read_frame(_formatContext, packet);
}

bool RetroFuturaGUI::MediaSource::IsOpen() const
{ 
    return _formatContext != nullptr; 
}

i32 RetroFuturaGUI::MediaSource::Seek(const i64 milliseconds)
{
    if(!_formatContext)
        return AVERROR(EINVAL);

    if(0 > milliseconds)
        return AVERROR(EINVAL);

    // With stream index -1 FFmpeg reads the timestamp in AV_TIME_BASE units (microseconds)
    i64 timestamp = av_rescale(milliseconds, AV_TIME_BASE, 1000);

    // That timestamp is absolute, and some containers don't start at zero.
    if(_formatContext->start_time != AV_NOPTS_VALUE)
        timestamp += _formatContext->start_time;

    // BACKWARD lands on the keyframe at or before the target instead of the one after it.
    return av_seek_frame(_formatContext, -1, timestamp, AVSEEK_FLAG_BACKWARD);
}