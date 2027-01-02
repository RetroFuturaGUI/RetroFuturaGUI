#include "AssetStream.hpp"
#include "AssetFiles.hpp"
#include "CardFiles.hpp"
#include "DiscFiles.hpp"
#include "StreamBuffer.hpp"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include <unistd.h>

struct RetroFuturaGUI::AssetStream::File
{
    AssetFiles::FoundFile _Found {};
    StreamBuffer _Buffer {};
    int _CardFile { -1 };
    u64 _RetryTime { 0 };
    bool
        _IsBuffering { false },
        _HasFailed { false };

    File() = default;
    File(const File&) = delete;
    File(File&&) = delete;
    File& operator=(const File&) = delete;
    File& operator=(File&&) = delete;

    ~File()
    {
        CloseCard();
    }

    bool OpenCard()
    {
        CloseCard();
        _CardFile = CardFiles::OpenFile(_Found._CardPath);
        return 0 <= _CardFile;
    }

    void CloseCard()
    {
        if(0 <= _CardFile)
            ::close(_CardFile);

        _CardFile = -1;
    }

    /// @brief Reads from the card, all of it or nothing
    bool ReadCard(const uSize place, std::span<u8> memory)
    {
        //libfat gives up on a file for good once it couldn't be read
        if(0 > _CardFile && !OpenCard())
            return false;

        if(0 > ::lseek(_CardFile, static_cast<off_t>(place), SEEK_SET) || static_cast<ssize_t>(memory.size()) != ::read(_CardFile, memory.data(), memory.size()))
        {
            CloseCard();
            return false;
        }

        return true;
    }
};

RetroFuturaGUI::AssetStream::~AssetStream()
{
    Close();
}

bool RetroFuturaGUI::AssetStream::Open(std::string_view name)
{
    Close();
    std::optional<AssetFiles::FoundFile> found { AssetFiles::Find(name) };

    if(!found)
        return false;

    std::shared_ptr<File> file { std::make_shared<File>() };
    file->_Found = std::move(*found);

    if(AssetFiles::Place::Card == file->_Found._Place && !file->OpenCard())
        return false;

    _file = std::move(file);
    return true;
}

void RetroFuturaGUI::AssetStream::Close()
{
    if(!_file)
        return;

    {
        const std::lock_guard lock { _mutex };
        std::erase(_files, _file);
    }

    _file.reset(); //the thread keeps it while it still reads into its memory
}

bool RetroFuturaGUI::AssetStream::IsOpen() const
{
    return _file != nullptr;
}

bool RetroFuturaGUI::AssetStream::StartBuffering(const uSize bytesPerSecond)
{
    if(!_file)
        return false;

    if(_file->_IsBuffering || AssetFiles::Place::Program == _file->_Found._Place)
        return true;

    const StreamBuffer::Refill refill { AssetFiles::Place::Disc == _file->_Found._Place ? StreamBuffer::Refill::InOneGo : StreamBuffer::Refill::Steadily };

    if(!_file->_Buffer.Open(_file->_Found._Size, bytesPerSecond, refill))
        return false;

    const std::lock_guard lock { _mutex };

    if(!startThread())
        return false;

    _file->_IsBuffering = true;
    _files.push_back(_file);
    wake();
    return true;
}

bool RetroFuturaGUI::AssetStream::IsReady() const
{
    if(!_file)
        return false;

    const std::lock_guard lock { _mutex };
    return !_file->_IsBuffering || _file->_Buffer.IsReady();
}

bool RetroFuturaGUI::AssetStream::HasFailed() const
{
    if(!_file)
        return false;

    const std::lock_guard lock { _mutex };
    return _file->_HasFailed;
}

uSize RetroFuturaGUI::AssetStream::Read(std::span<u8> bytes)
{
    if(!_file)
        return 0;

    if(!_file->_IsBuffering)
        return readDirectly(*_file, bytes);

    const std::lock_guard lock { _mutex };
    const uSize count { _file->_Buffer.Read(bytes) };

    if(_file->_Buffer.NeedsPart())
        wake();

    return count;
}

bool RetroFuturaGUI::AssetStream::Seek(const uSize position)
{
    if(!_file)
        return false;

    if(_file->_Found._Size < position)
        return false;

    const std::lock_guard lock { _mutex };
    _file->_Buffer.Seek(position);
    wake();
    return true;
}

void RetroFuturaGUI::AssetStream::ExpectJump(const uSize from, const uSize to)
{
    if(!_file)
        return;

    const std::lock_guard lock { _mutex };
    _file->_Buffer.ExpectJump(from, to);
    wake();
}

uSize RetroFuturaGUI::AssetStream::GetSize() const
{
    return _file ? _file->_Found._Size : 0;
}

uSize RetroFuturaGUI::AssetStream::readDirectly(File& file, std::span<u8> bytes)
{
    const uSize
        position { file._Buffer.GetPosition() },
        count { std::min(bytes.size(), file._Found._Size - position) };

    switch(file._Found._Place)
    {
        case AssetFiles::Place::Program:
            std::memcpy(bytes.data(), file._Found._Bytes.data() + position, count);
        break;
        case AssetFiles::Place::Card:
        {
            if(!file.ReadCard(position, bytes.first(count)))
                return 0;
        }
        break;
        case AssetFiles::Place::Disc:
        {
            if(static_cast<ssize_t>(count) != DiscFiles::Read(file._Found._DiscFile, position, bytes.first(count)))
                return 0;
        }
        break;
        default:
            return 0;
    }

    file._Buffer.Seek(position + count);
    return count;
}

bool RetroFuturaGUI::AssetStream::startThread()
{
    if(_isThreadRunning)
        return true;

    lwp_t thread { LWP_THREAD_NULL };
    _isThreadRunning = 0 == LWP_CreateThread(&thread, &AssetStream::run, nullptr, nullptr, _stackSize, _threadPriority);
    return _isThreadRunning;
}

void* RetroFuturaGUI::AssetStream::run(void*)
{
    std::shared_ptr<File> file {};
    DiscFiles::Turn turn {}; //kept until everything that is missing was read

    while(true)
    {
        std::optional<StreamBuffer::Part> part {};

        {
            std::unique_lock lock { _mutex };
            _hasNews = false;
            file = chooseFile(file);

            if(file)
                part = file->_Buffer.NextPart();

            if(!part)
            {
                if(turn.owns_lock())
                    turn.unlock();

                //One that failed is tried again without anyone asking
                const auto hasNews { [] { return _hasNews; } };

                if(std::ranges::any_of(_files, [](const std::shared_ptr<File>& stream) { return stream->_HasFailed; }))
                    _wake.wait_for(lock, std::chrono::milliseconds(_retryMilliseconds), hasNews);
                else
                    _wake.wait(lock, hasNews);

                continue;
            }
        }

        const std::span<u8> memory { part->_Memory, part->_Size };
        const bool isOnDisc { AssetFiles::Place::Disc == file->_Found._Place };

        if(isOnDisc && !turn.owns_lock())
            turn = DiscFiles::TakeTurn();

        const bool isRead { isOnDisc ? DiscFiles::ReadPart(turn, file->_Found._DiscFile, part->_Place, memory) : file->ReadCard(part->_Place, memory) };
        bool isReady { false };

        {
            const std::lock_guard lock { _mutex };
            file->_Buffer.FinishPart(isRead);
            file->_HasFailed = !isRead;
            file->_RetryTime = isRead ? 0 : gettime() + millisecs_to_ticks(_retryMilliseconds);
            isReady = file->_Buffer.IsReady();
        }

        if(!isOnDisc)
            usleep(isReady ? _calmCardPauseMicroseconds : _cardPauseMicroseconds);
    }
}

std::shared_ptr<RetroFuturaGUI::AssetStream::File> RetroFuturaGUI::AssetStream::chooseFile(const std::shared_ptr<File>& last)
{
    std::shared_ptr<File>
        kept {},
        shortest {};
    uSize shortestMilliseconds { 0 };

    for(const std::shared_ptr<File>& file : _files)
    {
        if(file->_RetryTime > gettime() || !file->_Buffer.NeedsPart())
            continue;

        const uSize milliseconds { file->_Buffer.GetMillisecondsAhead() };

        if(last == file)
            kept = file;

        if(shortest && shortestMilliseconds <= milliseconds)
            continue;

        shortest = file;
        shortestMilliseconds = milliseconds;
    }

    return kept && _urgentMilliseconds < shortestMilliseconds ? kept : shortest;
}

void RetroFuturaGUI::AssetStream::wake()
{
    _hasNews = true;
    _wake.notify_one();
}