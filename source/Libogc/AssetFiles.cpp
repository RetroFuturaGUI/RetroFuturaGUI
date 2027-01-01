#include "AssetFiles.hpp"
#include "DiscFiles.hpp"
#include "EmbeddedFiles.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <print>
#include <sys/stat.h>

const devoptab_t RetroFuturaGUI::AssetFiles::_device
{
    .name = "app",
    .structSize = sizeof(OpenFile),
    .open_r = &AssetFiles::open,
    .close_r = &AssetFiles::close,
    .read_r = &AssetFiles::read,
    .seek_r = &AssetFiles::seek,
    .fstat_r = &AssetFiles::describeOpen,
    .stat_r = &AssetFiles::describe,
    .lstat_r = &AssetFiles::describe
};

bool RetroFuturaGUI::AssetFiles::ExpectBesideApp(const AssetOwner& owner)
{
    _owner = owner;
    return true;
}

void RetroFuturaGUI::AssetFiles::Mount()
{
    const int device { AddDevice(&_device) };

    if(0 > device)
    {
        std::println("ERROR::ASSETFILES: the console has no room for another device");
        return;
    }

    setDefaultDevice(device);
}

bool RetroFuturaGUI::AssetFiles::FindBesideApp()
{
    if(!_owner._Identifier || _areBesideApp)
        return true;

    _areBesideApp = DiscFiles::Open() && isOwnDisc();
    return _areBesideApp;
}

const RetroFuturaGUI::AssetOwner& RetroFuturaGUI::AssetFiles::GetOwner()
{
    return _owner;
}

RetroFuturaGUI::LoadedFile RetroFuturaGUI::AssetFiles::Load(std::string_view name, std::string_view ending)
{
    const std::string_view tidied { tidyName(name) };
    const std::optional<std::span<const u8>> embedded { EmbeddedFiles::Find(tidied) };

    if(embedded)
        return LoadedFile { ._Bytes = *embedded };

    const std::optional<DiscFileTable::File> file { findBeside(tidied, ending) };

    if(!file || 0 == file->_Size)
        return {};

    AlignedMemory memory { AllocateAligned(file->_Size) };

    //The rest of the program needs some memory too
    if(!memory || !AllocateAligned(_keptMemory))
    {
        std::println("ERROR::ASSETFILES: no memory left for {} ({} bytes)", name, file->_Size);
        return {};
    }

    if(!DiscFiles::ReadWhole(*file, memory.get()))
    {
        std::println("ERROR::ASSETFILES: the drive can't read {}", name);
        return {};
    }

    DCFlushRange(memory.get(), file->_Size); //GX reads the memory itself past the processor's cache
    const std::span<const u8> bytes { memory.get(), file->_Size };
    return LoadedFile { ._Bytes = bytes, ._Memory = std::move(memory) };
}

bool RetroFuturaGUI::AssetFiles::Exists(std::string_view name, std::string_view ending)
{
    const std::string_view tidied { tidyName(name) };
    return EmbeddedFiles::Find(tidied).has_value() || findBeside(tidied, ending).has_value();
}

std::string_view RetroFuturaGUI::AssetFiles::tidyName(std::string_view name)
{
    const uSize colon { name.find(':') };

    if(std::string_view::npos != colon)
        name.remove_prefix(colon + 1);

    while(name.starts_with('/') || name.starts_with("./"))
        name.remove_prefix(1);

    if(_MaxPathLength < name.size())
        return {};

    if(std::ranges::any_of(name, [](const char character) { return 0x20 > static_cast<u8>(character); }))
        return {};

    if(".." == name || name.starts_with("../") || name.ends_with("/..") || std::string_view::npos != name.find("/../"))
        return {};

    return name;
}

std::optional<RetroFuturaGUI::DiscFileTable::File> RetroFuturaGUI::AssetFiles::findBeside(std::string_view tidiedName, std::string_view ending)
{
    if(!_areBesideApp || tidiedName.empty())
        return std::nullopt;

    return DiscFiles::Find(std::string(tidiedName).append(ending));
}

bool RetroFuturaGUI::AssetFiles::find(std::string_view name, OpenFile& file)
{
    const std::string_view tidied { tidyName(name) };
    const std::optional<std::span<const u8>> embedded { EmbeddedFiles::Find(tidied) };

    if(embedded)
    {
        file = OpenFile { ._Bytes = embedded->data(), ._Size = embedded->size() };
        return true;
    }

    const std::optional<DiscFileTable::File> beside { findBeside(tidied, {}) };

    if(!beside)
        return false;

    file = OpenFile { ._DiscFile = *beside, ._Size = beside->_Size };
    return true;
}

bool RetroFuturaGUI::AssetFiles::isOwnDisc()
{
    const std::optional<DiscFileTable::File> file { DiscFiles::Find("Assets/App.txt") };

    if(!file)
        return false;

    std::array<u8, 512> bytes {};
    const ssize_t count { DiscFiles::Read(*file, 0, bytes) };

    if(0 >= count)
        return false;

    //The identifier in the first line, the version in the second
    std::string_view text { reinterpret_cast<const char*>(bytes.data()), static_cast<uSize>(count) };
    const uSize lineEnd { text.find('\n') };

    if(_owner._Identifier != text.substr(0, lineEnd))
        return false;

    text.remove_prefix(std::string_view::npos == lineEnd ? text.size() : lineEnd + 1);

    if(_owner._Version && _owner._Version != text.substr(0, text.find('\n')))
        std::println("The files beside the app are from another version. This is version {}", _owner._Version);

    return true;
}

int RetroFuturaGUI::AssetFiles::open(_reent* reent, void* openFile, const char* path, int flags, int)
{
    if(!reent)
        return -1;

    if(!openFile)
        return -1;

    if(!path)
        return -1;

    if(O_RDONLY != (flags & O_ACCMODE))
    {
        reent->_errno = EROFS;
        return -1;
    }

    OpenFile file {};

    if(!find(path, file))
    {
        reent->_errno = ENOENT;
        return -1;
    }

    *static_cast<OpenFile*>(openFile) = file;
    return 0;
}

int RetroFuturaGUI::AssetFiles::close(_reent*, void*)
{
    return 0;
}

ssize_t RetroFuturaGUI::AssetFiles::read(_reent* reent, void* openFile, char* bytes, size_t length)
{
    if(!reent)
        return -1;

    OpenFile* opened { static_cast<OpenFile*>(openFile) };

    if(!opened)
        return -1;

    if(!bytes)
        return -1;

    if(!opened->_Bytes)
    {
        const ssize_t count { DiscFiles::Read(opened->_DiscFile, opened->_Position, { reinterpret_cast<u8*>(bytes), length }) };

        if(0 > count)
        {
            reent->_errno = EIO;
            return -1;
        }

        opened->_Position += static_cast<uSize>(count);
        return count;
    }

    const uSize count { std::min<uSize>(opened->_Size - opened->_Position, length) };
    std::memcpy(bytes, opened->_Bytes + opened->_Position, count);
    opened->_Position += count;
    return static_cast<ssize_t>(count);
}

off_t RetroFuturaGUI::AssetFiles::seek(_reent* reent, void* openFile, off_t offset, int direction)
{
    if(!reent)
        return -1;

    OpenFile* opened { static_cast<OpenFile*>(openFile) };

    if(!opened)
        return -1;

    const off_t
        size { static_cast<off_t>(opened->_Size) },
        from { SEEK_END == direction ? size : SEEK_CUR == direction ? static_cast<off_t>(opened->_Position) : 0 },
        position { from + offset };

    if(0 > position || size < position)
    {
        reent->_errno = EINVAL;
        return -1;
    }

    opened->_Position = static_cast<uSize>(position);
    return position;
}

int RetroFuturaGUI::AssetFiles::describeOpen(_reent*, void* openFile, struct stat* description)
{
    const OpenFile* opened { static_cast<const OpenFile*>(openFile) };

    if(!opened)
        return -1;

    if(!description)
        return -1;

    describeFile(opened->_Size, description);
    return 0;
}

int RetroFuturaGUI::AssetFiles::describe(_reent* reent, const char* path, struct stat* description)
{
    if(!reent)
        return -1;

    if(!path)
        return -1;

    if(!description)
        return -1;

    OpenFile file {};

    if(!find(path, file))
    {
        reent->_errno = ENOENT;
        return -1;
    }

    describeFile(file._Size, description);
    return 0;
}

void RetroFuturaGUI::AssetFiles::describeFile(const uSize size, struct stat* description)
{
    if(!description)
        return;

    *description = {};
    description->st_mode = S_IFREG | S_IRUSR | S_IRGRP | S_IROTH;
    description->st_size = static_cast<off_t>(size);
    description->st_nlink = 1;
}