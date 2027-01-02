/* The part of a file that is kept in memory while it plays. It decides what is read next and what is thrown away, but reads
   nothing itself. It uses nothing of the console, so it can be tested on a computer. AssetStream reads the files

   The file is split into blocks. The blocks that are needed next are kept in the order they will play. That way a loop's start
   is there before its end has played
*/
#pragma once
#include "AlignedMemory.hpp"
#include "IncludeHelper.hpp"
#include <array>
#include <optional>
#include <span>
#include <vector>

namespace RetroFuturaGUI
{
    class StreamBuffer final
    {
    public:
        enum class Refill : u32
        {
            Steadily, //a little at a time for a card
            InOneGo //everything once it runs low, so a disc's laser jumps much less
        };

        /// @brief What to read next
        struct Part
        {
            u8* _Memory { nullptr }; //on a multiple of 32
            uSize
                _Place { 0 }, //in the file
                _Size { 0 };
        };

        /// @brief Takes the memory for about ten seconds, or for the whole file when that is less
        /// @return false when there is no memory left
        bool Open(const uSize fileSize, const uSize bytesPerSecond, const Refill refill);

        /// @brief Copies the next bytes
        /// @return How many were there
        uSize Read(std::span<u8> bytes);

        /// @brief Goes on from another place. What is there already stays
        void Seek(const uSize position);
        uSize GetPosition() const;

        /// @brief Says that reading goes on at another place once it got to this one. 0 for both when it doesn't
        void ExpectJump(const uSize from, const uSize to);

        /// @brief Whether something should be read now
        bool NeedsPart() const;

        /// @brief Returns what to read now. Nothing until FinishPart was called for the last one
        std::optional<Part> NextPart();

        /// @brief Says that the last part was read, or that it couldn't be
        void FinishPart(const bool isRead);

        /// @brief Whether there is enough to start playing.+
        bool IsReady() const;

        /// @brief How long it can play without reading anything. The largest number when everything is there
        uSize GetMillisecondsAhead() const;

    private:
        struct Block
        {
            AlignedMemory _Memory { nullptr };
            uSize
                _Index { 0 }, //in the file
                _Size { 0 }; //bytes that are there from its start
        };

        static constexpr uSize
            _blockSize { 16 * 1024 },
            _steadyPartSize { 4 * 1024 }, //a card is read by the processor. More at once would hold up a frame
            _minBlockCount { 5 },
            _maxBlockCount { 25 }, //400 KB, ten seconds at 320 kbit/s
            _bufferedSeconds { 10 },
            _lowSeconds { 3 },
            _startSize { 64 * 1024 };

        /// @brief What plays next, as far as there are blocks for it
        struct Ahead
        {
            std::array<uSize, _maxBlockCount> _Wanted {}; //blocks in the order they play
            uSize
                _WantedCount { 0 },
                _Size { 0 }; //bytes that can play before one is missing
            bool _IsComplete { false }; //nothing is missing up to the file's end, or all around the loop
            std::optional<uSize> _Missing {}; //the first block that isn't there as a whole
        };

        std::vector<Block> _blocks {};
        std::optional<uSize> _loadingBlock {}; //its place in _blocks
        uSize
            _loadingSize { 0 },
            _fileSize { 0 },
            _bytesPerSecond { 1 },
            _position { 0 },
            _jumpFrom { 0 },
            _jumpTo { 0 };
        Refill _refill { Refill::Steadily };
        bool _isFilling { false }; //until everything is there again

        Ahead lookAhead() const;
        const Block* findBlock(const uSize index) const;

        /// @brief Whether anything is missing that shouldn't wait until later
        bool needsPart(const Ahead& ahead) const;
    };
}