#include "DiscFiles.hpp"
#include <algorithm>
#include <cstring>
#include <ogc/lwp_watchdog.h>
#include <print>
#include <unistd.h>

bool RetroFuturaGUI::DiscFiles::HasStartedProgram()
{
    return _discMark == *reinterpret_cast<const u32*>(_discIdAddress + _markOffset);
}

bool RetroFuturaGUI::DiscFiles::Open()
{
    const std::lock_guard lock { _mutex };
    _table = {};
    _tableMemory.reset();
    _blockLength = 0;

    if(!mount())
        return false;

    if(!_header)
        _header = AllocateAligned(_headerSize);

    if(!_header)
        return false;

    if(!read(_header.get(), _headerSize, 0))
        return false;

    if(_discMark != readNumber(_markOffset))
        return false;

    const u32
        place { readNumber(_tablePlaceOffset) },
        size { readNumber(_tableSizeOffset) };

    if(0 != place % 4 || 0 == size || DiscFileTable::_MaxTableSize < size || DiscFileTable::_DiscSize - size < place)
        return false;

    _tableMemory = AllocateAligned(size);

    if(!_tableMemory)
        return false;

    if(read(_tableMemory.get(), size, place) && _table.Open({ _tableMemory.get(), size }))
        return true;

    std::println("ERROR::DISCFILES: the disc's list of files is damaged");
    _tableMemory.reset();
    return false;
}

std::optional<RetroFuturaGUI::DiscFileTable::File> RetroFuturaGUI::DiscFiles::Find(std::string_view path)
{
    return _table.Find(path);
}

bool RetroFuturaGUI::DiscFiles::ReadWhole(const DiscFileTable::File& file, u8* memory)
{
    if(!memory)
        return false;

    if(0 == file._Size)
        return true;

    for(uSize done { 0 }; file._Size > done; done += _wholePartSize)
    {
        const uSize size { std::min<uSize>(file._Size - done, _wholePartSize) };

        if(!ReadPart(TakeTurn(), file, done, { memory + done, size }))
            return false;
    }

    return true;
}

ssize_t RetroFuturaGUI::DiscFiles::Read(const DiscFileTable::File& file, const uSize position, std::span<u8> bytes)
{
    const uSize count { file._Size <= position ? 0 : std::min<uSize>(file._Size - position, bytes.size()) };
    uSize done { 0 };

    while(count > done)
    {
        const Turn turn { TakeTurn() }; //for each block, so music can be read in between.

        if(!_block)
            _block = AllocateAligned(_blockSize);

        if(!_block)
            return -1;

        const u32 place { static_cast<u32>(file._Place + position + done) };

        if(0 == _blockLength || _blockPlace > place || _blockPlace + _blockLength <= place)
        {
            _blockPlace = place & ~static_cast<u32>(31);
            _blockLength = 0;
            const uSize wanted { std::min<uSize>(file._Place + file._Size - _blockPlace, _blockSize) }; //nothing behind the file, where the disc may end

            if(!read(_block.get(), wanted, _blockPlace))
                return -1;

            _blockLength = wanted;
        }

        const uSize
            start { place - _blockPlace },
            length { std::min(count - done, _blockLength - start) };
        std::memcpy(bytes.data() + done, _block.get() + start, length);
        done += length;
    }

    return static_cast<ssize_t>(done);
}

RetroFuturaGUI::DiscFiles::Turn RetroFuturaGUI::DiscFiles::TakeTurn()
{
    return Turn { _mutex };
}

bool RetroFuturaGUI::DiscFiles::ReadPart(const Turn& turn, const DiscFileTable::File& file, const uSize position, std::span<u8> memory)
{
    if(!turn.owns_lock())
        return false;

    if(!memory.data())
        return false;

    if(0 != position % 4 || file._Size < position || file._Size - position < memory.size())
        return false;

    return memory.empty() || read(memory.data(), memory.size(), file._Place + static_cast<u32>(position));
}

bool RetroFuturaGUI::DiscFiles::mount()
{
    DVD_Init(); //does nothing after the first time!

    //What an empty drive was asked stays with it, and goes on once there is a disc
    if(!_isMounting)
    {
        //libogc mounts only once. Later the drive starts over and says which disc it holds now
        if(_isMounted)
        {
            DVD_Reset(DVD_RESETHARD);
            usleep(_resetMicroseconds);
            DVD_ReadDiskID(&_mountCommand, reinterpret_cast<dvddiskid*>(_discIdAddress), nullptr);
        }
        else
            DVD_MountAsync(&_mountCommand, nullptr);

        _isMounting = true;
    }

    const u64 start { gettime() };

    while(_waitMilliseconds > ticks_to_millisecs(gettime() - start))
    {
        switch(DVD_GetCmdBlockStatus(&_mountCommand))
        {
            case DVD_STATE_END:
            {
                _isMounting = false;
                _isMounted = true;
                return true;
            }
            case DVD_STATE_FATAL_ERROR:
            case DVD_STATE_CANCELED:
            {
                _isMounting = false;
                return false;
            }
            case DVD_STATE_NO_DISK:
            case DVD_STATE_COVER_OPEN:
            case DVD_STATE_WRONG_DISK:
                return false;
            default:
            break;
        }

        VIDEO_WaitVSync();
    }

    return false;
}

bool RetroFuturaGUI::DiscFiles::read(u8* memory, const uSize length, const u32 place)
{
    const u32 rounded { static_cast<u32>((length + 31) & ~static_cast<uSize>(31)) };
    return 0 < DVD_ReadPrio(&_command, memory, rounded, place, 2);
}

u32 RetroFuturaGUI::DiscFiles::readNumber(const uSize offset)
{
    u32 number { 0 };
    std::memcpy(&number, _header.get() + offset, sizeof(number));
    return number;
}