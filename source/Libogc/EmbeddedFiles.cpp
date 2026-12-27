#include "EmbeddedFiles.hpp"
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <print>
#include <sys/stat.h>

const devoptab_t RetroFuturaGUI::EmbeddedFiles::_device
{
    .name = "embedded",
    .structSize = sizeof(OpenFile),
    .open_r = &EmbeddedFiles::open,
    .close_r = &EmbeddedFiles::close,
    .read_r = &EmbeddedFiles::read,
    .seek_r = &EmbeddedFiles::seek,
    .fstat_r = &EmbeddedFiles::describeOpen,
    .stat_r = &EmbeddedFiles::describe,
    .lstat_r = &EmbeddedFiles::describe
};

bool RetroFuturaGUI::EmbeddedFiles::Add(std::span<const EmbeddedFile> files)
{
    getFiles().insert(getFiles().end(), files.begin(), files.end());
    return true;
}

void RetroFuturaGUI::EmbeddedFiles::Mount()
{
    if(getFiles().empty())
        return;

    const int device { AddDevice(&_device) };

    if(0 > device)
    {
        std::println("ERROR::EMBEDDEDFILES: the console has no room for another device");
        return;
    }

    setDefaultDevice(device);
}

std::span<const u8> RetroFuturaGUI::EmbeddedFiles::GetBytes(std::string_view name)
{
    const EmbeddedFile* file { find(name) };

    if(!file)
        return {};

    return { file->_Start, file->_End };
}

std::vector<RetroFuturaGUI::EmbeddedFile>& RetroFuturaGUI::EmbeddedFiles::getFiles()
{
    static std::vector<EmbeddedFile> files {};
    return files;
}

const RetroFuturaGUI::EmbeddedFile* RetroFuturaGUI::EmbeddedFiles::find(std::string_view name)
{
    const uSize colon { name.find(':') };

    if(std::string_view::npos != colon)
        name.remove_prefix(colon + 1);

    while(name.starts_with('/') || name.starts_with("./"))
        name.remove_prefix(1);

    const auto found { std::ranges::find_if(getFiles(), [name](const EmbeddedFile& file) { return name == file._Name; }) };

    if(getFiles().end() == found)
        return nullptr;

    return &*found;
}

uSize RetroFuturaGUI::EmbeddedFiles::getSize(const EmbeddedFile& file)
{
    return static_cast<uSize>(file._End - file._Start);
}

int RetroFuturaGUI::EmbeddedFiles::open(_reent* reent, void* openFile, const char* path, int flags, int)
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

    const EmbeddedFile* file { find(path) };

    if(!file)
    {
        reent->_errno = ENOENT;
        return -1;
    }

    *static_cast<OpenFile*>(openFile) = OpenFile { ._File = file, ._Position = 0 };
    return 0;
}

int RetroFuturaGUI::EmbeddedFiles::close(_reent*, void*)
{
    return 0;
}

ssize_t RetroFuturaGUI::EmbeddedFiles::read(_reent*, void* openFile, char* bytes, size_t length)
{
    OpenFile* opened { static_cast<OpenFile*>(openFile) };

    if(!opened)
        return -1;

    if(!bytes)
        return -1;

    const uSize
        left { getSize(*opened->_File) - opened->_Position },
        count { std::min<uSize>(left, length) };
    std::memcpy(bytes, opened->_File->_Start + opened->_Position, count);
    opened->_Position += count;
    return static_cast<ssize_t>(count);
}

off_t RetroFuturaGUI::EmbeddedFiles::seek(_reent* reent, void* openFile, off_t offset, int direction)
{
    if(!reent)
        return -1;

    OpenFile* opened { static_cast<OpenFile*>(openFile) };

    if(!opened)
        return -1;

    const off_t
        size { static_cast<off_t>(getSize(*opened->_File)) },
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

int RetroFuturaGUI::EmbeddedFiles::describeOpen(_reent*, void* openFile, struct stat* description)
{
    const OpenFile* opened { static_cast<const OpenFile*>(openFile) };

    if(!opened)
        return -1;

    if(!description)
        return -1;

    describeFile(*opened->_File, description);
    return 0;
}

int RetroFuturaGUI::EmbeddedFiles::describe(_reent* reent, const char* path, struct stat* description)
{
    if(!reent)
        return -1;

    if(!path)
        return -1;

    if(!description)
        return -1;

    const EmbeddedFile* file { find(path) };

    if(!file)
    {
        reent->_errno = ENOENT;
        return -1;
    }

    describeFile(*file, description);
    return 0;
}

void RetroFuturaGUI::EmbeddedFiles::describeFile(const EmbeddedFile& file, struct stat* description)
{
    if(!description)
        return;

    *description = {};
    description->st_mode = S_IFREG | S_IRUSR | S_IRGRP | S_IROTH;
    description->st_size = static_cast<off_t>(getSize(file));
    description->st_nlink = 1;
}
