#include "Mp3Reader.hpp"
#include <algorithm>
#include <cstring>
#include <limits>

//Only miniaudio's MP3 decoder. Kept to this file. MiniaudioImpl.cpp compiles the whole library for the desktop
#define MINIAUDIO_IMPLEMENTATION
#define MA_API static
#define MA_NO_DEVICE_IO
#define MA_NO_THREADING
#define MA_NO_ENGINE
#define MA_NO_NODE_GRAPH
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_GENERATION
#define MA_NO_ENCODING
#define MA_NO_WAV
#define MA_NO_FLAC
#define MA_NO_RUNTIME_LINKING
#define MA_DR_MP3_ONLY_MP3 //no layer 1 and 2.
#define ma_atomic_global_lock mp3ReaderAtomicLock //the one name MA_API doesn't keep to this file

#if defined(_WIN32) && !defined(NOMINMAX)
    #define NOMINMAX //miniaudio includes windows.h, whose min and max would replace the standard ones
#endif

#if defined(_MSC_VER)
    #pragma warning(push, 0)
    #pragma warning(disable: 4505 5046) //most of its functions aren't used here
#endif

#include <miniaudio.h>

#if defined(_MSC_VER)
    #pragma warning(pop)
#endif

struct RetroFuturaGUI::Mp3Reader::Decoder
{
    ma_dr_mp3dec _State {};
};

RetroFuturaGUI::Mp3Reader::Mp3Reader() : _decoder(std::make_unique<Decoder>()) {}
RetroFuturaGUI::Mp3Reader::~Mp3Reader() = default;

bool RetroFuturaGUI::Mp3Reader::Open(IByteSource& source)
{
    Close();

    if(0 == source.GetSize() || std::numeric_limits<u32>::max() < source.GetSize())
        return false;

    _source = &source;
    _audioEnd = source.GetSize();

    if(jump(0) && skipTags() && findFirstFrame() && Seek(0))
        return true;

    Close();
    return false;
}

void RetroFuturaGUI::Mp3Reader::Close()
{
    _source = nullptr;
    _seekTable.reset();
    _places.clear();
    _format = {};
    _bufferStart = 0;
    _bufferEnd = 0;
    _bufferPlace = 0;
    _audioStart = 0;
    _tableStart = 0;
    _audioEnd = 0;
    _decodedStart = 0;
    _decodedEnd = 0;
    _sampleCount = 0;
    _position = 0;
    _loopStart = 0;
    _loopEnd = 0;
    _startDelay = 0;
    _averageFrameSize = 0;
    _isConstantBitRate = false;
    _isSampleCountKnown = false;
    _isLooping = false;
    _hasEnded = false;
}

bool RetroFuturaGUI::Mp3Reader::IsOpen() const
{
    return _source != nullptr;
}

uSize RetroFuturaGUI::Mp3Reader::Read(std::span<i16> samples)
{
    if(!_source)
        return 0;

    const uSize
        channelCount { _format._ChannelCount },
        wantedCount { samples.size() / channelCount };
    uSize count { 0 };

    while(wantedCount > count && !_hasEnded)
    {
        if(getEnd() <= _position)
        {
            _hasEnded = !repeat();
            continue;
        }

        if(_decodedStart == _decodedEnd)
        {
            const Progress progress { decodeFrame() };

            if(Progress::Waiting == progress)
                break;

            if(Progress::Ended == progress)
            {
                if(_isFrameIndexExact && !_isSampleCountKnown)
                {
                    _sampleCount = _position;
                    _isSampleCountKnown = true;
                }

                _hasEnded = !repeat();
            }

            continue;
        }

        const uSize copiedCount { static_cast<uSize>(std::min<u64>(std::min(wantedCount - count, _decodedEnd - _decodedStart), getEnd() - _position)) };
        std::copy_n(_decoded.begin() + _decodedStart * channelCount, copiedCount * channelCount, samples.begin() + count * channelCount);
        _decodedStart += copiedCount;
        _position += copiedCount;

        if(!_isSampleCountKnown)
            _sampleCount = std::max(_sampleCount, _position); //an estimate can be too low

        count += copiedCount;
        _hasLoopedWithoutSamples = false;
    }

    return count;
}

bool RetroFuturaGUI::Mp3Reader::Seek(const u64 sample)
{
    if(!_source)
        return false;

    _position = std::min(sample, _sampleCount);
    _wantedSample = _position + _startDelay;
    _hasEnded = false;
    _hasLoopedWithoutSamples = false;
    _firstDecodedFrame = getLeadFrame(_position);
    return jumpToFrame(_firstDecodedFrame);
}

bool RetroFuturaGUI::Mp3Reader::SetLoop(const bool isLooping, const u64 startSample, const u64 endSample)
{
    if(!_source)
        return false;

    if(_sampleCount <= startSample)
        return false;

    if(0 != endSample && startSample >= endSample)
        return false;

    _isLooping = isLooping;
    _loopStart = startSample;
    _loopEnd = endSample;
    announceLoop();
    return true;
}

bool RetroFuturaGUI::Mp3Reader::HasEnded() const
{
    return _hasEnded;
}

u64 RetroFuturaGUI::Mp3Reader::GetPosition() const
{
    return std::min(_position, _sampleCount); //after an estimated seek it can count past the end
}

u64 RetroFuturaGUI::Mp3Reader::GetSampleCount() const
{
    return _sampleCount;
}

u32 RetroFuturaGUI::Mp3Reader::GetSampleRate() const
{
    return _format._SampleRate;
}

u32 RetroFuturaGUI::Mp3Reader::GetChannelCount() const
{
    return _format._ChannelCount;
}

uSize RetroFuturaGUI::Mp3Reader::GetBytesPerSecond() const
{
    if(!_source)
        return 0;

    return static_cast<uSize>(_averageFrameSize * _format._SampleRate / (_format._SampleCount * _frameSizeScale));
}

std::optional<RetroFuturaGUI::Mp3Reader::FrameHeader> RetroFuturaGUI::Mp3Reader::readHeader(std::span<const u8> bytes)
{
    //In kbit/s, for layer 3 of MPEG 1 and of MPEG 2 and 2.5
    static constexpr std::array<std::array<u16, 15>, 2> bitRates
    {{
        { 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320 },
        { 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160 }
    }};
    static constexpr std::array<u32, 3> sampleRates { 44100, 48000, 32000 };

    if(_headerSize > bytes.size())
        return std::nullopt;

    if(0xFF != bytes[0] || 0xE0 != (bytes[1] & 0xE0))
        return std::nullopt;

    const u32
        version { static_cast<u32>(bytes[1] >> 3) & 3 }, //0 is MPEG 2.5, 2 is MPEG 2 and 3 is MPEG 1
        layer { static_cast<u32>(bytes[1] >> 1) & 3 }, //1 is layer 3
        bitRateIndex { static_cast<u32>(bytes[2] >> 4) },
        sampleRateIndex { static_cast<u32>(bytes[2] >> 2) & 3 };

    if(1 == version || 1 != layer || 0 == bitRateIndex || 15 == bitRateIndex || 3 == sampleRateIndex)
        return std::nullopt;

    const bool
        isMpeg1 { 3 == version },
        isMono { 3 == (bytes[3] >> 6) },
        isPadded { 0 != (bytes[2] & 2) };
    FrameHeader header {};
    header._SampleRate = sampleRates[sampleRateIndex] >> (isMpeg1 ? 0 : 2 == version ? 1 : 2);
    header._ChannelCount = isMono ? 1 : 2;
    header._BitRate = bitRates[isMpeg1 ? 0 : 1][bitRateIndex] * 1000u;
    header._SampleCount = isMpeg1 ? 1152 : 576;
    header._Size = header._SampleCount / 8 * header._BitRate / header._SampleRate + (isPadded ? 1 : 0);
    header._IsPadded = isPadded;
    header._SideInfoSize = isMpeg1 ? (isMono ? 17 : 32) : (isMono ? 9 : 17);

    //The lowest bit rates have frames too small for what has to be in them
    return _headerSize + header._SideInfoSize > header._Size ? std::nullopt : std::optional(header);
}

bool RetroFuturaGUI::Mp3Reader::isSameFormat(std::span<const u8> bytes) const
{
    return _headerSize <= bytes.size() && _firstHeader[0] == bytes[0] && 0 == ((_firstHeader[1] ^ bytes[1]) & 0xFE) && 0 == ((_firstHeader[2] ^ bytes[2]) & 0x0C);
}

u32 RetroFuturaGUI::Mp3Reader::readNumber(std::span<const u8> bytes, const uSize offset)
{
    if(bytes.size() < 4 || bytes.size() - 4 < offset)
        return 0;

    return static_cast<u32>(bytes[offset]) << 24 | static_cast<u32>(bytes[offset + 1]) << 16 | static_cast<u32>(bytes[offset + 2]) << 8 | bytes[offset + 3];
}

bool RetroFuturaGUI::Mp3Reader::skipTags()
{
    static constexpr uSize tagHeaderSize { 10 };

    for(uSize tag { 0 }; _maxTagCount > tag; ++tag)
    {
        if(Progress::Ready != fill(tagHeaderSize))
            return false;

        const std::span<const u8> bytes { getBuffered() };

        if(0 != std::memcmp(bytes.data(), "ID3", 3))
            return true;

        //Seven bits of every byte count, so a size never looks like a frame
        const uSize
            size { static_cast<uSize>(bytes[6] & 0x7F) << 21 | static_cast<uSize>(bytes[7] & 0x7F) << 14 | static_cast<uSize>(bytes[8] & 0x7F) << 7 | static_cast<uSize>(bytes[9] & 0x7F) },
            footerSize { 0 != (bytes[5] & 0x10) ? tagHeaderSize : 0 },
            left { _audioEnd - _bufferPlace };

        if(left <= tagHeaderSize + size + footerSize)
            return false;

        if(!jump(_bufferPlace + tagHeaderSize + size + footerSize))
            return false;
    }

    return true;
}

bool RetroFuturaGUI::Mp3Reader::findFirstFrame()
{
    for(uSize searched { 0 }; _maxSearchSize > searched; ++searched, drop(1))
    {
        if(Progress::Waiting == fill(2 * _maxFrameSize + _headerSize))
            return false;

        const std::span<const u8> bytes { getBuffered() };

        if(_headerSize > bytes.size())
            return false;

        const std::optional<FrameHeader> header { readHeader(bytes) };

        if(!header || header->_Size > bytes.size())
            continue;

        std::copy_n(bytes.begin(), _headerSize, _firstHeader.begin());
        const std::span<const u8> second { bytes.subspan(header->_Size) };
        const std::optional<FrameHeader> secondHeader { readHeader(second) };

        //A file may hold a single frame or two
        if(!second.empty() && (!secondHeader || !isSameFormat(second)))
            continue;

        if(secondHeader && second.size() >= secondHeader->_Size + _headerSize && !isSameFormat(second.subspan(secondHeader->_Size)))
            continue;

        _format = *header;
        _audioStart = _bufferPlace;
        _tableStart = _bufferPlace;

        if(Progress::Waiting == fill(_bufferSize))
            return false;

        readInfoFrame(getBuffered());
        _places.push_back(static_cast<u32>(_audioStart));
        return true;
    }

    return false;
}

void RetroFuturaGUI::Mp3Reader::readInfoFrame(std::span<const u8> frames)
{
    static constexpr uSize
        vbriOffset { _headerSize + 32 },
        vbriSize { 18 },
        delayOffset { 21 }; //from the encoder's name
    const std::span<const u8>
        frame { frames.first(_format._Size) },
        next { frames.subspan(_format._Size) },
        info { frame.subspan(_headerSize + _format._SideInfoSize) };
    const bool
        isXing { 8 <= info.size() && 0 == std::memcmp(info.data(), "Xing", 4) },
        isInfo { 8 <= info.size() && 0 == std::memcmp(info.data(), "Info", 4) };

    if(!isXing && !isInfo)
    {
        const bool isVbri { vbriOffset + vbriSize <= frame.size() && 0 == std::memcmp(frame.data() + vbriOffset, "VBRI", 4) };
        _audioStart += isVbri ? _format._Size : 0;
        measure(isVbri ? next : frames, isVbri ? readNumber(frame, vbriOffset + 14) : 0, 0);
        return;
    }

    //What is there follows in this order
    static constexpr u32
        hasFrameCount { 1 },
        hasSize { 2 },
        hasSeekTable { 4 },
        hasQuality { 8 };
    const u32 parts { readNumber(info, 4) };
    uSize offset { 8 };
    u32
        frameCount { 0 },
        endPadding { 0 };

    if(0 != (parts & hasFrameCount))
    {
        frameCount = readNumber(info, offset);
        offset += 4;
    }

    if(0 != (parts & hasSize))
    {
        const uSize size { readNumber(info, offset) };
        offset += 4;

        if(_format._Size < size && _audioEnd - _tableStart >= size)
            _audioEnd = _tableStart + size;
    }

    if(0 != (parts & hasSeekTable))
    {
        if(info.size() >= offset + _seekTableSize)
        {
            _seekTable.emplace();
            std::copy_n(info.begin() + offset, _seekTableSize, _seekTable->begin());
        }

        offset += _seekTableSize;
    }

    offset += 0 != (parts & hasQuality) ? 4 : 0;

    //Encoders add silence on both ends and say how much (12 bits for each)
    if(info.size() >= offset + delayOffset + 3 && 0 != info[offset])
    {
        const std::span<const u8> delays { info.subspan(offset + delayOffset) };
        const u32
            startPadding { static_cast<u32>(delays[0]) << 4 | static_cast<u32>(delays[1]) >> 4 },
            padding { (static_cast<u32>(delays[1]) & 0xF) << 8 | delays[2] };
        _startDelay = startPadding + _decoderDelay;
        endPadding = _decoderDelay < padding ? padding - _decoderDelay : 0;
    }

    _audioStart += _format._Size;
    _isConstantBitRate = isInfo;
    measure(next, frameCount, endPadding);
}

void RetroFuturaGUI::Mp3Reader::measure(std::span<const u8> frames, const u64 frameCount, const u32 endPadding)
{
    const FrameHeader first { readHeader(frames).value_or(_format) };
    const u64
        size { _audioEnd > _audioStart ? _audioEnd - _audioStart : 0 },
        bytesTimesRate { static_cast<u64>(first._SampleCount) / 8 * first._BitRate },
        paddedSize { bytesTimesRate * _frameSizeScale / first._SampleRate },
        unpaddedSize { bytesTimesRate / first._SampleRate * _frameSizeScale };

    //More frames than the file has room for are a lie
    _isSampleCountKnown = 0 < frameCount && size / (_headerSize + _format._SideInfoSize) >= frameCount;
    _averageFrameSize = hasPaddedFrame(frames) ? paddedSize : unpaddedSize;

    if(_isSampleCountKnown)
    {
        static constexpr u64 tolerance { 50 }; //a fiftieth
        const u64
            measured { std::clamp<u64>(size * _frameSizeScale / frameCount, _frameSizeScale, _maxFrameSize * _frameSizeScale) },
            paddedDifference { std::max(measured, paddedSize) - std::min(measured, paddedSize) },
            unpaddedDifference { std::max(measured, unpaddedSize) - std::min(measured, unpaddedSize) };

        //Measured is slightly off, which adds up over a long file. With a constant bit rate there are only these two sizes
        if(!_isConstantBitRate || paddedSize / tolerance < paddedDifference)
            _averageFrameSize = measured;
        else
            _averageFrameSize = paddedDifference < unpaddedDifference ? paddedSize : unpaddedSize;
    }

    const u64
        estimatedFrameCount { (size * _frameSizeScale + _averageFrameSize / 2) / _averageFrameSize },
        sampleCount { (_isSampleCountKnown ? frameCount : estimatedFrameCount) * _format._SampleCount },
        cutCount { static_cast<u64>(_startDelay) + endPadding };
    _sampleCount = cutCount < sampleCount ? sampleCount - cutCount : 0;
}

bool RetroFuturaGUI::Mp3Reader::hasPaddedFrame(std::span<const u8> frames) const
{
    while(isSameFormat(frames))
    {
        const std::optional<FrameHeader> header { readHeader(frames) };

        if(!header)
            return false;

        if(header->_IsPadded)
            return true;

        frames = frames.subspan(std::min(header->_Size, frames.size()));
    }

    return false;
}

RetroFuturaGUI::Mp3Reader::Progress RetroFuturaGUI::Mp3Reader::fill(const uSize size)
{
    if(!_source)
        return Progress::Ended;

    if(_bufferEnd - _bufferStart >= size)
        return Progress::Ready;

    std::memmove(_buffer.data(), _buffer.data() + _bufferStart, _bufferEnd - _bufferStart);
    _bufferEnd -= _bufferStart;
    _bufferStart = 0;
    const uSize
        left { _audioEnd - std::min(_audioEnd, _bufferPlace + _bufferEnd) },
        wanted { std::min(left, _bufferSize - _bufferEnd) };
    _bufferEnd += std::min(wanted, _source->Read(std::span(_buffer).subspan(_bufferEnd, wanted)));

    if(_bufferEnd >= size)
        return Progress::Ready;

    return _audioEnd <= _bufferPlace + _bufferEnd ? Progress::Ended : Progress::Waiting;
}

std::span<const u8> RetroFuturaGUI::Mp3Reader::getBuffered() const
{
    return std::span(_buffer).subspan(_bufferStart, _bufferEnd - _bufferStart);
}

void RetroFuturaGUI::Mp3Reader::drop(const uSize size)
{
    const uSize dropped { std::min(size, _bufferEnd - _bufferStart) };
    _bufferStart += dropped;
    _bufferPlace += dropped;
}

RetroFuturaGUI::Mp3Reader::Progress RetroFuturaGUI::Mp3Reader::findFrame(FrameHeader& header)
{
    for(; _maxSearchSize > _searchedSize; ++_searchedSize, drop(1), _isAtFrame = false)
    {
        if(Progress::Waiting == fill(_maxFrameSize + _headerSize))
            return Progress::Waiting;

        const std::span<const u8> bytes { getBuffered() };

        if(_headerSize > bytes.size())
            return Progress::Ended;

        if(!isSameFormat(bytes))
            continue;

        const std::optional<FrameHeader> found { readHeader(bytes) };

        if(!found || found->_Size > bytes.size())
            continue;

        //After an estimated jump or damage, any bytes could look like a header. The next frame has to follow where it says
        const std::span<const u8> next { bytes.subspan(found->_Size) };

        if(!_isAtFrame && _headerSize <= next.size() && !isSameFormat(next))
            continue;

        header = *found;
        _searchedSize = 0;
        _isAtFrame = true;
        return Progress::Ready;
    }

    return Progress::Ended;
}

RetroFuturaGUI::Mp3Reader::Progress RetroFuturaGUI::Mp3Reader::decodeFrame()
{
    if(!_decoder)
        return Progress::Ended;

    FrameHeader header {};
    const Progress progress { findFrame(header) };

    if(Progress::Ready != progress)
        return progress;

    if(_isFrameIndexFromPlace)
    {
        //The place divided by a frame's average size (rounded to the nearest)
        _frameIndex = (static_cast<u64>(_bufferPlace - _audioStart) * _frameSizeScale + _averageFrameSize / 2) / _averageFrameSize;
        _isFrameIndexFromPlace = false;
    }

    if(_isFrameIndexExact && _maxPlaceCount > _places.size() && _places.size() * _framesPerPlace == _frameIndex)
    {
        _places.push_back(static_cast<u32>(_bufferPlace));

        if(_isLooping)
            announceLoop();
    }

    const u64
        frame { _frameIndex++ },
        firstSample { frame * _format._SampleCount };

    if(_firstDecodedFrame > frame)
    {
        drop(header._Size);
        return Progress::Ready;
    }

    //Exactly one frame so the decoder never looks for another by itself
    ma_dr_mp3dec_frame_info info {};
    std::array<i16, _maxFrameSampleCount * 2> samples;
    const i32 count { ma_dr_mp3dec_decode_frame(&_decoder->_State, getBuffered().data(), static_cast<i32>(header._Size), samples.data(), &info) };
    drop(header._Size);

    if(static_cast<i32>(_format._SampleCount) != count)
        samples.fill(0);

    //A frame may be mono in a stereo file and the other way round
    for(uSize sample { 0 }; _format._SampleCount > sample; ++sample)
    {
        const i16
            left { samples[sample * header._ChannelCount] },
            right { samples[sample * header._ChannelCount + header._ChannelCount - 1] };

        if(1 == _format._ChannelCount)
        {
            _decoded[sample] = static_cast<i16>((static_cast<i32>(left) + right) / 2);
            continue;
        }

        _decoded[sample * 2] = left;
        _decoded[sample * 2 + 1] = right;
    }

    //It may have landed behind the wanted sample when the place was an estimate
    if(_wantedSample < firstSample)
    {
        _position += firstSample - _wantedSample;
        _wantedSample = firstSample;
    }

    _decodedEnd = _format._SampleCount;
    _decodedStart = static_cast<uSize>(std::min<u64>(_wantedSample - firstSample, _decodedEnd));
    _wantedSample += _decodedEnd - _decodedStart;
    return Progress::Ready;
}

bool RetroFuturaGUI::Mp3Reader::jump(const uSize place)
{
    if(!_source)
        return false;

    if(!_decoder)
        return false;

    ma_dr_mp3dec_init(&_decoder->_State);
    _bufferStart = 0;
    _bufferEnd = 0;
    _bufferPlace = place;
    _searchedSize = 0;
    _decodedStart = 0;
    _decodedEnd = 0;
    return _source->Seek(place);
}

u64 RetroFuturaGUI::Mp3Reader::getLeadFrame(const u64 sample) const
{
    const u64 frame { (sample + _startDelay) / _format._SampleCount };
    return _leadFrameCount < frame ? frame - _leadFrameCount : 0;
}

bool RetroFuturaGUI::Mp3Reader::isPlaceKnown(const u64 frame) const
{
    return !_places.empty() && (_places.size() + 1) * _framesPerPlace > frame;
}

uSize RetroFuturaGUI::Mp3Reader::getPlace(const u64 frame) const
{
    if(!isPlaceKnown(frame))
        return estimatePlace(frame);

    return _places[static_cast<uSize>(std::min<u64>(frame / _framesPerPlace, _places.size() - 1))];
}

void RetroFuturaGUI::Mp3Reader::announceLoop()
{
    if(!_source)
        return;

    if(!_isLooping)
    {
        _source->ExpectJump(0, 0);
        return;
    }

    const u64
        endFrame { (std::min(_loopEnd, _sampleCount) + _startDelay) / _format._SampleCount + 1 },
        endPlace { endFrame / _framesPerPlace + 1 }; //the first one noted behind the end
    uSize end { _audioEnd };

    //Too late costs a little memory, but too early a gap. The buffer runs ahead of what plays, and an estimate can be off by a second
    if(0 != _loopEnd && _places.size() > endPlace)
        end = _places[static_cast<uSize>(endPlace)] + _bufferSize;
    else if(0 != _loopEnd)
        end = estimatePlace(endFrame) + _bufferSize + (_isConstantBitRate ? 0 : GetBytesPerSecond());

    _source->ExpectJump(std::min(end, _audioEnd), getPlace(getLeadFrame(_loopStart)));
}

bool RetroFuturaGUI::Mp3Reader::jumpToFrame(const u64 frame)
{
    if(_places.empty())
        return false;

    //Passing over a few frames from a known place is exact and reads little
    if(isPlaceKnown(frame))
    {
        _frameIndex = std::min<u64>(frame / _framesPerPlace, _places.size() - 1) * _framesPerPlace;
        _isFrameIndexExact = true;
        _isFrameIndexFromPlace = false;
        _isAtFrame = true;
        return jump(getPlace(frame));
    }

    _frameIndex = frame;
    _isFrameIndexExact = false;
    _isAtFrame = false;
    _isFrameIndexFromPlace = !_seekTable || _isConstantBitRate;
    return jump(getPlace(frame));
}

uSize RetroFuturaGUI::Mp3Reader::estimatePlace(const u64 frame) const
{
    const u64
        frameCount { (_sampleCount + _startDelay) / _format._SampleCount + 1 },
        size { _audioEnd - std::min(_audioEnd, _tableStart) };
    u64 place { 0 };

    if(!_seekTable || _isConstantBitRate)
    {
        static constexpr u64 roundingSize { 4 }; //frames lie a byte or so off the average
        place = _audioStart + frame * _averageFrameSize / _frameSizeScale;
        place -= std::min(roundingSize, place);
    }
    else
    {
        const u64
            permyriad { std::min<u64>(frame * 10000 / frameCount, 9999) },
            entry { permyriad / 100 },
            start { (*_seekTable)[static_cast<uSize>(entry)] },
            end { std::max<u64>(start, _seekTableSize - 1 > entry ? (*_seekTable)[static_cast<uSize>(entry + 1)] : 256) };
        place = _tableStart + size * (start * 100 + (end - start) * (permyriad % 100)) / 25600;
    }

    return static_cast<uSize>(std::clamp<u64>(place, _audioStart, std::max(_audioStart, _audioEnd)));
}

bool RetroFuturaGUI::Mp3Reader::repeat()
{
    if(!_isLooping || _hasLoopedWithoutSamples)
        return false;

    if(!Seek(_loopStart))
        return false;

    _hasLoopedWithoutSamples = true;
    return true;
}

u64 RetroFuturaGUI::Mp3Reader::getEnd() const
{
    //After an estimated seek the position may be off and the music's end would be cut off
    const bool isPositionExact { _isFrameIndexExact || _isConstantBitRate };
    const u64 end { _isSampleCountKnown && isPositionExact ? _sampleCount : std::numeric_limits<u64>::max() };
    return _isLooping && 0 != _loopEnd ? std::min(_loopEnd, end) : end;
}