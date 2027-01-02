#include "AssetFiles.hpp"
#include "CardFiles.hpp"
#include "DiscFiles.hpp"
#include "EmbeddedFiles.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <print>
#include <sys/stat.h>
#include <unistd.h>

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
    if(!_owner._Identifier || Place::None != _besideApp)
        return true;

    //A drive without a disc takes long to say so. An app that came from a card is found there first
    if(DiscFiles::HasStartedProgram())
        return isBesideApp(Place::Disc) || isBesideApp(Place::Card);

    return isBesideApp(Place::Card) || isBesideApp(Place::Disc);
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

    const std::string path { std::string(tidied).append(ending) };
    OpenFile file {};

    if(!findBeside(path, file) || 0 == file._Size)
        return {};

    AlignedMemory memory { AllocateAligned(file._Size) };

    //The rest of the program needs some memory too
    if(!memory || !AllocateAligned(_keptMemory))
    {
        std::println("ERROR::ASSETFILES: no memory left for {} ({} bytes)", name, file._Size);
        return {};
    }

    const std::span<u8> bytes { memory.get(), file._Size };

    if(Place::Card == _besideApp ? !CardFiles::ReadWhole(path, bytes) : !DiscFiles::ReadWhole(file._DiscFile, memory.get()))
    {
        std::println("ERROR::ASSETFILES: the {} can't read {}", Place::Card == _besideApp ? "card" : "drive", name);
        return {};
    }

    DCFlushRange(bytes.data(), bytes.size()); //GX reads the memory itself past the processor's cache
    return LoadedFile { ._Bytes = bytes, ._Memory = std::move(memory) };
}

bool RetroFuturaGUI::AssetFiles::Exists(std::string_view name, std::string_view ending)
{
    const std::string_view tidied { tidyName(name) };
    OpenFile file {};
    return EmbeddedFiles::Find(tidied).has_value() || findBeside(std::string(tidied).append(ending), file);
}

std::optional<RetroFuturaGUI::AssetFiles::FoundFile> RetroFuturaGUI::AssetFiles::Find(std::string_view name)
{
    OpenFile file {};

    if(!find(name, file))
        return std::nullopt;

    if(file._Bytes)
        return FoundFile { ._Place = Place::Program, ._Bytes = { file._Bytes, file._Size }, ._Size = file._Size };

    return FoundFile { ._Place = _besideApp, ._DiscFile = file._DiscFile, ._CardPath = std::string(tidyName(name)), ._Size = file._Size };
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

    if(std::ranges::any_of(name, [](const char character) { return 0x20 > static_cast<u8>(character) || '\\' == character; }))
        return {};

    if(".." == name || name.starts_with("../") || name.ends_with("/..") || std::string_view::npos != name.find("/../"))
        return {};

    return name;
}

bool RetroFuturaGUI::AssetFiles::findBeside(const std::string& path, OpenFile& file)
{
    switch(_besideApp)
    {
        case Place::Card:
        {
            const std::optional<uSize> size { CardFiles::FindSize(path) };

            if(!size)
                return false;

            file = OpenFile { ._Size = *size };
            return true;
        }
        case Place::Disc:
        {
            const std::optional<DiscFileTable::File> found { DiscFiles::Find(path) };

            if(!found)
                return false;

            file = OpenFile { ._DiscFile = *found, ._Size = found->_Size };
            return true;
        }
        default:
            return false;
    }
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

    return findBeside(std::string(tidied), file);
}

bool RetroFuturaGUI::AssetFiles::isBesideApp(const Place place)
{
    const AssetOwner::Match match { Place::Card == place ? CardFiles::Open(_owner) : compareDisc() };

    if(AssetOwner::Match::None == match)
        return false;

    if(AssetOwner::Match::OtherVersion == match)
        std::println("The files beside the app are from another version. This is version {}", _owner._Version);

    _besideApp = place;
    return true;
}

RetroFuturaGUI::AssetOwner::Match RetroFuturaGUI::AssetFiles::compareDisc()
{
    if(!DiscFiles::Open())
        return AssetOwner::Match::None;

    const std::optional<DiscFileTable::File> file { DiscFiles::Find("Assets/App.txt") };

    if(!file)
        return AssetOwner::Match::None;

    std::array<u8, AssetOwner::_MaxFileSize> bytes {};
    const ssize_t count { DiscFiles::Read(*file, 0, bytes) };

    if(0 >= count)
        return AssetOwner::Match::None;

    return _owner.Compare({ reinterpret_cast<const char*>(bytes.data()), static_cast<uSize>(count) });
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

    if(!file._Bytes && Place::Card == _besideApp)
    {
        file._CardFile = CardFiles::OpenFile(tidyName(path));

        if(0 > file._CardFile)
        {
            reent->_errno = EIO;
            return -1;
        }
    }

    *static_cast<OpenFile*>(openFile) = file;
    return 0;
}

int RetroFuturaGUI::AssetFiles::close(_reent*, void* openFile)
{
    const OpenFile* opened { static_cast<const OpenFile*>(openFile) };

    if(!opened)
        return -1;

    return 0 > opened->_CardFile ? 0 : ::close(opened->_CardFile);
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
        const ssize_t count { 0 > opened->_CardFile ? DiscFiles::Read(opened->_DiscFile, opened->_Position, { reinterpret_cast<u8*>(bytes), length }) : ::read(opened->_CardFile, bytes, std::min<uSize>(length, CardFiles::_MaxPartSize)) };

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

    if(0 <= opened->_CardFile && 0 > ::lseek(opened->_CardFile, position, SEEK_SET))
    {
        reent->_errno = EIO;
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