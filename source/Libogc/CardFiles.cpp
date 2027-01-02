#include "CardFiles.hpp"
#include <algorithm>
#include <cstring>
#include <dirent.h>
#include <dvm.h>
#include <fcntl.h>
#include <gccore.h>
#include <ogc/exi.h>
#include <ogc/lwp_watchdog.h>
#include <sdcard/gcsd.h>
#include <sys/iosupport.h>
#include <sys/stat.h>
#include <unistd.h>

template<const DISC_INTERFACE& driver>
constexpr DISC_INTERFACE RetroFuturaGUI::CardFiles::makeReader()
{
    return DISC_INTERFACE
    {
        .ioType = DEVICE_TYPE_GC_SD,
        .features = FEATURE_MEDIUM_CANREAD,
        .startup = &CardFiles::startCard<driver>,
        .isInserted = [] { return driver.isInserted(); },
        .readSectors = &CardFiles::readCard<driver>,
        .writeSectors = &CardFiles::refuseWriting,
        .clearStatus = [] { return driver.clearStatus(); },
        .shutdown = [] { return driver.shutdown(); }
    };
}

const std::array<DISC_INTERFACE, 3> RetroFuturaGUI::CardFiles::_readers
{
    makeReader<__io_gcsd2>(), //SD2SP2 in Serial Port 2
    makeReader<__io_gcsda>(), //SD Gecko in memory card slot A
    makeReader<__io_gcsdb>() //and in slot B
};

RetroFuturaGUI::AssetOwner::Match RetroFuturaGUI::CardFiles::Open(const AssetOwner& owner)
{
    _folder.clear();
    const std::vector<std::string> roots { mount() };
    const std::string ownFolder { loaderFolder() };
    AssetOwner::Match best { AssetOwner::Match::None };

    if(!ownFolder.empty())
    {
        for(const std::string& root : roots)
            tryFolder(owner, root + ownFolder, best);
    }

    //The files beside the program are its own, whatever version they are
    if(AssetOwner::Match::None == best)
    {
        for(const std::string& root : roots)
            searchPartition(owner, root, best);
    }

    for(uSize reader { 0 }; _readers.size() > reader; ++reader)
    {
        if(!_folder.starts_with(readerDevice(reader)))
            unmount(reader);
    }

    return best;
}

std::optional<uSize> RetroFuturaGUI::CardFiles::FindSize(std::string_view path)
{
    if(_folder.empty() || path.empty() || _MaxPathLength < path.size())
        return std::nullopt;

    struct stat description {};

    if(0 != ::stat((_folder + std::string(path)).c_str(), &description))
        return std::nullopt;

    if(!S_ISREG(description.st_mode) || 0 > description.st_size)
        return std::nullopt;

    return static_cast<uSize>(description.st_size);
}

bool RetroFuturaGUI::CardFiles::ReadWhole(std::string_view path, std::span<u8> memory)
{
    const int file { OpenFile(path) };

    if(0 > file)
        return false;

    uSize done { 0 };

    while(memory.size() > done)
    {
        const ssize_t count { ::read(file, memory.data() + done, std::min(memory.size() - done, _MaxPartSize)) };

        if(0 >= count)
            break;

        done += static_cast<uSize>(count);
    }

    ::close(file);
    return memory.size() == done;
}

int RetroFuturaGUI::CardFiles::OpenFile(std::string_view path)
{
    if(_folder.empty() || path.empty() || _MaxPathLength < path.size())
        return -1;

    return ::open((_folder + std::string(path)).c_str(), O_RDONLY);
}

void RetroFuturaGUI::CardFiles::searchPartition(const AssetOwner& owner, const std::string& root, AssetOwner::Match& best)
{
    tryFolder(owner, root, best);

    if(owner._Name)
        tryFolder(owner, root + owner._Name + "/", best);

    const std::string apps { root + "apps/" };
    DIR* folder { AssetOwner::Match::SameVersion == best ? nullptr : ::opendir(apps.c_str()) };

    if(!folder)
        return;

    for(uSize count { 0 }; _maxAppFolderCount > count && AssetOwner::Match::SameVersion != best; ++count)
    {
        const dirent* entry { ::readdir(folder) };

        if(!entry)
            break;

        if('.' != entry->d_name[0])
            tryFolder(owner, apps + entry->d_name + "/", best);
    }

    ::closedir(folder);
}

void RetroFuturaGUI::CardFiles::tryFolder(const AssetOwner& owner, const std::string& folder, AssetOwner::Match& best)
{
    if(AssetOwner::Match::SameVersion == best)
        return;

    const int file { ::open((folder + "Assets/App.txt").c_str(), O_RDONLY) };

    if(0 > file)
        return;

    std::array<char, AssetOwner::_MaxFileSize> bytes {};
    const ssize_t count { ::read(file, bytes.data(), bytes.size()) };
    ::close(file);

    if(0 >= count)
        return;

    const AssetOwner::Match match { owner.Compare({ bytes.data(), static_cast<uSize>(count) }) };

    if(match <= best)
        return;

    best = match;
    _folder = folder;
}

std::string RetroFuturaGUI::CardFiles::loaderFolder()
{
    if(!__system_argv || ARGV_MAGIC != __system_argv->argvMagic || 1 > __system_argv->argc || !__system_argv->argv)
        return {};

    const char* program { __system_argv->argv[0] };

    if(!program)
        return {};

    const uSize length { strnlen(program, _maxLoaderPathLength) };

    if(_maxLoaderPathLength == length)
        return {};

    //Such as sd:/apps/my-app/default.dol
    std::string_view path { program, length };
    const uSize colon { path.find(':') };

    if(std::string_view::npos != colon)
        path.remove_prefix(colon + 1);

    while(path.starts_with('/'))
        path.remove_prefix(1);

    const uSize nameStart { path.rfind('/') };
    return std::string::npos == nameStart ? std::string {} : std::string(path.substr(0, nameStart + 1));
}

std::vector<std::string> RetroFuturaGUI::CardFiles::mount()
{
    std::vector<std::string> roots {};
    waitForSlots();

    for(uSize reader { 0 }; _readers.size() > reader; ++reader)
    {
        unmount(reader);

        if(0 == dvmProbeMountDiscIface(readerDevice(reader).c_str(), &_readers[reader], _cachePageCount, _cachePageSectorCount))
            continue;

        for(u32 partition { 0 }; _maxPartitionCount > partition; ++partition)
        {
            const std::string device { partitionDevice(reader, partition) };

            if(0 <= FindDevice(device.c_str()))
                roots.push_back(device + "/");
        }
    }

    return roots;
}

void RetroFuturaGUI::CardFiles::unmount(const uSize reader)
{
    for(u32 partition { 0 }; _maxPartitionCount > partition; ++partition)
        dvmUnmountVolume(partitionDevice(reader, partition).c_str());
}

void RetroFuturaGUI::CardFiles::waitForSlots()
{
    const u64 start { gettime() };

    while(_settleMilliseconds > ticks_to_millisecs(gettime() - start) && (0 == EXI_ProbeEx(EXI_CHANNEL_0) || 0 == EXI_ProbeEx(EXI_CHANNEL_1)))
        VIDEO_WaitVSync();
}

std::string RetroFuturaGUI::CardFiles::readerDevice(const uSize reader)
{
    return _deviceName + std::string(1, static_cast<char>('a' + reader));
}

std::string RetroFuturaGUI::CardFiles::partitionDevice(const uSize reader, const u32 partition)
{
    return readerDevice(reader) + (0 == partition ? "" : std::to_string(partition + 1)) + ":";
}

template<const DISC_INTERFACE& driver>
bool RetroFuturaGUI::CardFiles::startCard()
{
    driver.shutdown();
    return driver.startup();
}

template<const DISC_INTERFACE& driver>
bool RetroFuturaGUI::CardFiles::readCard(sec_t firstSector, sec_t sectorCount, void* memory)
{
    if(driver.readSectors(firstSector, sectorCount, memory))
        return true;

    return startCard<driver>() && driver.readSectors(firstSector, sectorCount, memory);
}

bool RetroFuturaGUI::CardFiles::refuseWriting(sec_t, sec_t, const void*)
{
    return false;
}