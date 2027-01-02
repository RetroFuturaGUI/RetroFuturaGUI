/* Plays an MP3 file piece by piece, never holding more than a few KB of it. miniaudio's decoder does the decoding. Everything
   around it is here. Finding the frames, the exact start and end, seeking and loops. It uses nothing of a console, so it can be
   tested on a computer. Files can be changed by anyone, so nothing they say is trusted without a check

   A frame is a piece of an MP3 file, 1152 or 576 samples long. A sample here is one moment in all channels together
*/
#pragma once
#include "IByteSource.hpp"
#include "config.hpp"
#include <array>
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace RetroFuturaGUI
{
    class Mp3Reader final
    {
    public:
        Mp3Reader();
        Mp3Reader(const Mp3Reader&) = delete;
        Mp3Reader(Mp3Reader&&) = delete;
        Mp3Reader& operator=(const Mp3Reader&) = delete;
        Mp3Reader& operator=(Mp3Reader&&) = delete;
        ~Mp3Reader();

        /// @brief Reads what the file says about itself and goes to its first sample. All bytes it asks for have to be there at once
        /// @param source Has to outlive the reader, or its next Close
        /// @return false when it's no MP3, or one with a bit rate of its own (free format)
        bool Open(IByteSource& source);
        void Close();
        bool IsOpen() const;

        /// @brief Decodes the next samples. The channels side by side as in left, right, left, right
        /// @param samples Room for whole samples of GetChannelCount() channels
        /// @return How many samples it decoded. Fewer than there is room for at the end (HasEnded), or while the source has no more bytes yet
        uSize Read(std::span<i16> samples);

        /// @brief Goes to a sample. Exact where the file was played already or has a constant bit rate, else close to it
        bool Seek(const u64 sample);

        /// @brief Repeats the part between two samples without a gap. Takes effect at once
        /// @param endSample Exclusive, 0 for the file's end
        /// @return false when the end isn't after the start, or the start lies behind the file's end. Then the loop stays as it was
        bool SetLoop(const bool isLooping, const u64 startSample, const u64 endSample);

        /// @brief Whether the last sample was read. Never while it loops, unless the file holds nothing more to play
        bool HasEnded() const;

        /// @brief The sample Read gives next
        u64 GetPosition() const;

        /// @brief How many samples the file has. An estimate when it doesn't say so itself until it was played to its end
        u64 GetSampleCount() const;
        u32 GetSampleRate() const;
        u32 GetChannelCount() const;

        /// @brief How many bytes of the file one second takes on average
        uSize GetBytesPerSecond() const;

    private:
        struct Decoder; //miniaudio's, known to Mp3Reader.cpp only

        /// @brief What the four bytes in front of every frame tell
        struct FrameHeader
        {
            u32
                _SampleRate { 0 },
                _ChannelCount { 0 },
                _BitRate { 0 }, //per second
                _SampleCount { 0 };
            uSize
                _Size { 0 }, //of the frame in bytes (its own 4 included)
                _SideInfoSize { 0 };
            bool _IsPadded { false }; //one byte longer
        };

        enum class Progress : u32
        {
            Ready,
            Waiting, //for bytes of the source
            Ended
        };

        static constexpr uSize
            _headerSize { 4 },
            _maxFrameSize { 1441 }, //320 kbit/s at 32 kHz with a byte of padding
            _maxFrameSampleCount { 1152 },
            _bufferSize { 4096 },
            _maxSearchSize { 64 * 1024 }, //bytes without a frame until it gives up.#
            _maxTagCount { 8 }, //ID3 tags in a row
            _maxPlaceCount { 65536 }, //about 15 hours
            _seekTableSize { 100 };
        static constexpr u64 _frameSizeScale { 65536 };
        static constexpr u32
            _framesPerPlace { 32 },
            _leadFrameCount { 10 }, //decoded before the wanted one, since a frame uses what up to 511 bytes before it hold
            _decoderDelay { 529 }; //samples every MP3 decoder starts late by

        std::unique_ptr<Decoder> _decoder;
        IByteSource* _source { nullptr };
        std::array<u8, _bufferSize> _buffer {};
        std::array<i16, _maxFrameSampleCount * 2> _decoded {}; //the frame Read takes its samples from
        std::array<u8, 4> _firstHeader {}; //what the other frames' headers are compared with
        std::optional<std::array<u8, _seekTableSize>> _seekTable {}; //how far into the file each percent of its length lies, in 256ths
        std::vector<u32> _places {}; //where every 32nd frame starts, as far as it was played
        FrameHeader _format {}; //the first frame's
        uSize
            _bufferStart { 0 }, //the first byte not used yet
            _bufferEnd { 0 },
            _bufferPlace { 0 }, //of _bufferStart in the file
            _audioStart { 0 }, //the first frame with audio in the file
            _tableStart { 0 }, //what the seek table counts from
            _audioEnd { 0 },
            _searchedSize { 0 }, //bytes without a frame so far
            _decodedStart { 0 }, //in samples
            _decodedEnd { 0 };
        u64
            _sampleCount { 0 },
            _position { 0 },
            _loopStart { 0 },
            _loopEnd { 0 }, //0 for the file's end
            _frameIndex { 0 }, //of the next frame
            _firstDecodedFrame { 0 }, //those before it are passed over without decoding
            _averageFrameSize { 0 }, //in 65536ths of a byte
            _wantedSample { 0 }; //counted from the first frame's start. Those before it are dropped
        u32 _startDelay { 0 }; //samples before the music starts
        bool
            _isConstantBitRate { false },
            _isSampleCountKnown { false }, //else it plays until the file ends
            _isFrameIndexExact { false },
            _isFrameIndexFromPlace { false }, //to be worked out at the next frame
            _isAtFrame { false }, //no need to search for the next one
            _isLooping { false },
            _hasLoopedWithoutSamples { false },
            _hasEnded { false };

        /// @brief Reads a frame's header.
        /// @return Nothing when these bytes aren't one. A free format's neither.
        static std::optional<FrameHeader> readHeader(std::span<const u8> bytes);

        /// @brief Whether a header belongs to the same file as the first one. The channels and the bit rate may differ
        bool isSameFormat(std::span<const u8> bytes) const;

        static u32 readNumber(std::span<const u8> bytes, const uSize offset);

        /// @brief Goes past the tags in front of the music, which can hold whole pictures
        bool skipTags();

        /// @brief Finds the first frame, and the two after it agree that it's one
        bool findFirstFrame();

        /// @brief Reads the frame that tells about the file instead of holding music, where there is one. Xing, Info or VBRI
        /// @param frames Starts with the first frame. What follows it shows how large the others are
        void readInfoFrame(std::span<const u8> frames);

        /// @brief Works out the length and the average size of a frame
        /// @param frames Starts with the first frame that holds audio
        /// @param frameCount What the file says, 0 when it doesn't
        void measure(std::span<const u8> frames, const u64 frameCount, const u32 endPadding);

        /// @brief Whether any of these frames is a byte longer to keep the bit rate. Not every encoder does that
        bool hasPaddedFrame(std::span<const u8> frames) const;

        /// @brief Makes sure that so many bytes lie in the buffer
        /// @return Ended when the file has fewer left. They are in the buffer then
        Progress fill(const uSize size);
        std::span<const u8> getBuffered() const;
        void drop(const uSize size);

        /// @brief Brings the next frame to the buffer's start, past anything that isn't one
        Progress findFrame(FrameHeader& header);

        /// @brief Decodes the next frame. One that can't be decoded becomes silence, so what follows stays in its place
        Progress decodeFrame();

        /// @brief Goes to a place in the file and forgets what was decoded
        bool jump(const uSize place);

        /// @brief The frame to start decoding at, so that a sample comes out as it should
        u64 getLeadFrame(const u64 sample) const;

        /// @brief Whether a frame was played already or lies shortly behind those that were
        bool isPlaceKnown(const u64 frame) const;

        /// @brief Where a frame lies, or about where it may when it wasn't played yet
        uSize getPlace(const u64 frame) const;

        /// @brief Tells the source where the loop jumps, as well as that is known by now
        void announceLoop();

        /// @brief Goes to a frame, or close to it. The frame found there sets _frameIndex
        bool jumpToFrame(const u64 frame);

        /// @brief Where a frame lies going by the seek table, or by a frame's average size without one
        uSize estimatePlace(const u64 frame) const;

        /// @brief Goes back to the loop's start
        /// @return false when there is no loop, or nothing in it to play
        bool repeat();

        /// @brief The sample after the last one to play. The largest number when only the file's end tells
        u64 getEnd() const;
    };
}