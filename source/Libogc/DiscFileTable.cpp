#include "DiscFileTable.hpp"
#include <algorithm>
#include <array>

bool RetroFuturaGUI::DiscFileTable::Open(std::span<const u8> table)
{
    _table = {};
    _entryCount = 0;

    if(_entrySize > table.size() || _MaxTableSize < table.size())
        return false;

    //The first entry is the disc's own folder. It holds the number of entries
    _table = table;
    const u32 entryCount { readNumber(0, 2) };

    if(isFolder(0) && 0 < entryCount && table.size() / _entrySize >= entryCount)
    {
        _entryCount = entryCount;

        if(areEntriesIntact())
            return true;
    }

    _table = {};
    _entryCount = 0;
    return false;
}

std::optional<RetroFuturaGUI::DiscFileTable::File> RetroFuturaGUI::DiscFileTable::Find(std::string_view path) const
{
    if(path.empty() || _MaxPathLength < path.size())
        return std::nullopt;

    u32
        entry { 1 },
        end { _entryCount };

    while(end > entry)
    {
        const uSize slash { path.find('/') };
        const bool isWantedFolder { std::string_view::npos != slash };

        if(isFolder(entry) != isWantedFolder || readName(entry) != path.substr(0, slash))
        {
            entry = isFolder(entry) ? readNumber(entry, 2) : entry + 1;
            continue;
        }

        if(!isWantedFolder)
            return File { ._Place = readNumber(entry, 1), ._Size = readNumber(entry, 2) };

        end = readNumber(entry, 2);
        ++entry;
        path.remove_prefix(slash + 1);
    }

    return std::nullopt;
}

bool RetroFuturaGUI::DiscFileTable::areEntriesIntact() const
{
    std::array<OpenFolder, _maxDepth> folders {};
    folders[0] = OpenFolder { ._Index = 0, ._End = _entryCount, ._PathLength = 0 };
    uSize depth { 0 };

    for(u32 entry { 1 }; entry < _entryCount; ++entry)
    {
        while(folders[depth]._End <= entry)
            --depth; //never below 0, since the disc's own folder ends behind the last entry

        const std::string_view name { readName(entry) };

        if(name.empty())
            return false;

        const uSize pathLength { folders[depth]._PathLength + name.size() };

        if(_MaxPathLength < pathLength)
            return false;

        const u32
            first { readNumber(entry, 1) },
            second { readNumber(entry, 2) };

        if(!isFolder(entry))
        {
            //Compared this way around, a huge number can't run over
            if(0 != first % 4 || _DiscSize < second || _DiscSize - second < first)
                return false;

            continue;
        }

        //A folder says which one it lies in and where its entries end
        if(folders[depth]._Index != first || entry >= second || folders[depth]._End < second)
            return false;

        if(_maxDepth <= depth + 1)
            return false;

        ++depth;
        folders[depth] = OpenFolder { ._Index = entry, ._End = second, ._PathLength = pathLength + 1 };
    }

    return true;
}

std::string_view RetroFuturaGUI::DiscFileTable::readName(const u32 entry) const
{
    const std::span<const u8> names { _table.subspan(_entryCount * _entrySize) };
    const u32
        numbers { readNumber(entry, 0) },
        kind { numbers >> 24 },
        place { numbers & 0x00FFFFFF };

    if(_folderKind < kind || names.size() <= place)
        return {};

    const std::span<const u8> rest { names.subspan(place, std::min<uSize>(names.size() - place, _MaxPathLength + 1)) };
    const auto end { std::ranges::find(rest, u8 { 0 }) };

    if(rest.end() == end)
        return {};

    const std::string_view name { reinterpret_cast<const char*>(rest.data()), static_cast<uSize>(end - rest.begin()) };
    const bool hasForeign { std::ranges::any_of(rest.begin(), end, [](const u8 character) { return 0x20 > character || 0x7F == character || '/' == character || '\\' == character || ':' == character; }) };

    if(hasForeign || "." == name || ".." == name)
        return {};

    return name;
}

bool RetroFuturaGUI::DiscFileTable::isFolder(const u32 entry) const
{
    return _folderKind == readNumber(entry, 0) >> 24;
}

u32 RetroFuturaGUI::DiscFileTable::readNumber(const u32 entry, const uSize number) const
{
    const u8* bytes { _table.data() + entry * _entrySize + number * 4 };
    return static_cast<u32>(bytes[0]) << 24 | static_cast<u32>(bytes[1]) << 16 | static_cast<u32>(bytes[2]) << 8 | bytes[3];
}