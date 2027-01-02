#include "StreamBuffer.hpp"
#include <algorithm>
#include <cstring>
#include <limits>

bool RetroFuturaGUI::StreamBuffer::Open(const uSize fileSize, const uSize bytesPerSecond, const Refill refill)
{
    _blocks.clear();
    _loadingBlock.reset();
    _isFilling = false;
    _fileSize = fileSize;
    _bytesPerSecond = std::clamp<uSize>(bytesPerSecond, 1, _maxBlockCount * _blockSize);
    _refill = refill;
    const uSize
        fileBlockCount { fileSize / _blockSize + (0 == fileSize % _blockSize ? 0 : 1) },
        wantedCount { _bytesPerSecond * _bufferedSeconds / _blockSize + 2 }, //it seldom starts right at a block's start
        blockCount { std::min(fileBlockCount, std::clamp(wantedCount, _minBlockCount, _maxBlockCount)) };
    _blocks.reserve(blockCount);

    for(uSize block { 0 }; blockCount > block; ++block)
    {
        AlignedMemory memory { AllocateAligned(_blockSize) };

        if(!memory)
        {
            _blocks.clear();
            return false;
        }

        _blocks.push_back(Block { ._Memory = std::move(memory) });
    }

    return true;
}

uSize RetroFuturaGUI::StreamBuffer::Read(std::span<u8> bytes)
{
    uSize count { 0 };

    while(bytes.size() > count)
    {
        const Block* block { findBlock(_position / _blockSize) };
        const uSize start { _position % _blockSize };

        if(!block || block->_Size <= start)
            break;

        const uSize size { std::min(block->_Size - start, bytes.size() - count) };
        std::memcpy(bytes.data() + count, block->_Memory.get() + start, size);
        _position += size;
        count += size;
    }

    //It wants to go on behind the place where it was said to jump
    if(0 == count && !bytes.empty() && _jumpFrom == _position)
        ExpectJump(0, 0);

    return count;
}

void RetroFuturaGUI::StreamBuffer::Seek(const uSize position)
{
    _position = position;
}

uSize RetroFuturaGUI::StreamBuffer::GetPosition() const
{
    return _position;
}

void RetroFuturaGUI::StreamBuffer::ExpectJump(const uSize from, const uSize to)
{
    _jumpFrom = from;
    _jumpTo = to;
}

bool RetroFuturaGUI::StreamBuffer::NeedsPart() const
{
    return !_loadingBlock && needsPart(lookAhead());
}

std::optional<RetroFuturaGUI::StreamBuffer::Part> RetroFuturaGUI::StreamBuffer::NextPart()
{
    if(_loadingBlock)
        return std::nullopt;

    const Ahead ahead { lookAhead() };
    _isFilling = needsPart(ahead);

    if(!_isFilling || !ahead._Missing)
        return std::nullopt;

    const std::span<const uSize> wanted { std::span(ahead._Wanted).first(ahead._WantedCount) };
    auto block { std::ranges::find_if(_blocks, [&ahead](const Block& candidate) { return 0 < candidate._Size && *ahead._Missing == candidate._Index; }) };

    //The block isn't there at all. It takes the place of one that isn't needed any more
    if(_blocks.end() == block)
    {
        block = std::ranges::find(_blocks, uSize { 0 }, &Block::_Size);

        if(_blocks.end() == block)
            block = std::ranges::find_if(_blocks, [wanted](const Block& candidate) { return !std::ranges::contains(wanted, candidate._Index); });

        if(_blocks.end() == block)
            return std::nullopt;

        block->_Index = *ahead._Missing;
        block->_Size = 0;
    }

    const uSize
        place { block->_Index * _blockSize + block->_Size },
        left { std::min(_fileSize - place, _blockSize - block->_Size) };
    _loadingBlock = static_cast<uSize>(block - _blocks.begin());
    _loadingSize = Refill::Steadily == _refill ? std::min(left, _steadyPartSize) : left;
    return Part { ._Memory = block->_Memory.get() + block->_Size, ._Place = place, ._Size = _loadingSize };
}

void RetroFuturaGUI::StreamBuffer::FinishPart(const bool isRead)
{
    if(!_loadingBlock)
        return;

    if(isRead)
        _blocks[*_loadingBlock]._Size += _loadingSize;

    _loadingBlock.reset();

    //Once everything is there it waits until it runs low again
    if(!lookAhead()._Missing)
        _isFilling = false;
}

bool RetroFuturaGUI::StreamBuffer::IsReady() const
{
    const Ahead ahead { lookAhead() };
    return ahead._IsComplete || !ahead._Missing || std::min(_startSize, _bytesPerSecond * _lowSeconds) <= ahead._Size;
}

uSize RetroFuturaGUI::StreamBuffer::GetMillisecondsAhead() const
{
    const Ahead ahead { lookAhead() };
    return ahead._IsComplete ? std::numeric_limits<uSize>::max() : ahead._Size * 1000 / _bytesPerSecond; //400 KB at most, so it fits
}

RetroFuturaGUI::StreamBuffer::Ahead RetroFuturaGUI::StreamBuffer::lookAhead() const
{
    Ahead ahead {};
    uSize position { _position };
    bool hasGap { false };

    while(true)
    {
        if(_jumpTo < _jumpFrom && _jumpFrom == position)
            position = _jumpTo;

        const uSize index { position / _blockSize };

        if(_fileSize <= position || std::ranges::contains(std::span(ahead._Wanted).first(ahead._WantedCount), index))
        {
            ahead._IsComplete = !hasGap;
            return ahead;
        }

        if(_blocks.size() <= ahead._WantedCount)
            return ahead;

        ahead._Wanted[ahead._WantedCount++] = index;
        const Block* block { findBlock(index) };
        const uSize
            start { index * _blockSize },
            end { std::min(start + _blockSize, _fileSize) },
            filledEnd { start + (block ? block->_Size : 0) };
        const bool isJumping { _jumpTo < _jumpFrom && position < _jumpFrom && end >= _jumpFrom };
        const uSize
            playedEnd { isJumping ? _jumpFrom : end },
            readyEnd { std::clamp(filledEnd, position, playedEnd) };

        if(!hasGap)
            ahead._Size += readyEnd - position;

        hasGap = hasGap || playedEnd > readyEnd;

        if(!ahead._Missing && end > filledEnd)
            ahead._Missing = index;

        position = playedEnd;
    }
}

const RetroFuturaGUI::StreamBuffer::Block* RetroFuturaGUI::StreamBuffer::findBlock(const uSize index) const
{
    const auto found { std::ranges::find_if(_blocks, [index](const Block& block) { return 0 < block._Size && index == block._Index; }) };
    return _blocks.end() == found ? nullptr : &*found;
}

bool RetroFuturaGUI::StreamBuffer::needsPart(const Ahead& ahead) const
{
    if(!ahead._Missing)
        return false;

    if(Refill::Steadily == _refill || _isFilling)
        return true;

    return !ahead._IsComplete && _bytesPerSecond * _lowSeconds > ahead._Size;
}