//Mp3Reader on a file's bytes. The first byte sets how many bytes arrive at once. The second where it seeks to and loops
#include "FuzzSetup.hpp"
#include "Mp3Reader.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

namespace
{
    /// @brief Bytes that arrive in parts, with nothing new every third time
    class SlowSource final : public RetroFuturaGUI::IByteSource
    {
    public:
        SlowSource(std::span<const u8> bytes, const uSize partSize) : _bytes(bytes), _partSize(partSize) {}

        uSize Read(std::span<u8> bytes) override
        {
            if(_IsSlow && 0 == ++_readCount % 3)
                return 0;

            const uSize count { std::min({ bytes.size(), _bytes.size() - _position, _IsSlow ? _partSize : bytes.size() }) };
            std::copy_n(_bytes.begin() + _position, count, bytes.begin());
            _position += count;
            return count;
        }

        bool Seek(const uSize position) override
        {
            if(_bytes.size() < position)
                std::abort(); //the reader promises not to

            _position = position;
            return true;
        }

        void ExpectJump(const uSize from, const uSize to) override
        {
            if(_bytes.size() < from || _bytes.size() < to)
                std::abort(); //neither of them may lie behind the file
        }

        uSize GetSize() const override { return _bytes.size(); }

        bool _IsSlow { false };

    private:
        std::span<const u8> _bytes {};
        uSize
            _partSize { 0 },
            _position { 0 },
            _readCount { 0 };
    };
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if(2 > size)
        return 0;

    SlowSource source { { data + 2, size - 2 }, 1 + static_cast<uSize>(data[0]) * 8 };
    RetroFuturaGUI::Mp3Reader reader {};

    if(!reader.Open(source))
        return 0;

    source._IsSlow = true;
    std::array<i16, 2 * 700> samples;

    const auto play = [&](const uSize maxReadCount)
    {
        for(uSize read { 0 }; maxReadCount > read && !reader.HasEnded(); ++read)
        {
            const uSize count { reader.Read(samples) };

            if(samples.size() / reader.GetChannelCount() < count)
                std::abort();
        }
    };

    const u64 target { reader.GetSampleCount() * data[1] / 255 };
    reader.Seek(target);
    play(6);
    reader.Seek(0);
    play(60);
    reader.SetLoop(true, target, 0 == (data[0] & 1) ? 0 : target + 1 + data[1]);
    play(30);
    reader.Seek(target);
    play(6);
    return 0;
}