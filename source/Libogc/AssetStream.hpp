/* One of the app's files read a little at a time, such as music too large for the memory. AssetFiles finds it, so it can lie on
   the disc, on a card or in the program. A thread for all streams together reads ahead, so reading never waits once StartBuffering
   was called
*/
#pragma once
#include "IByteSource.hpp"
#include "IncludeHelper.hpp"
#include <condition_variable>
#include <memory>
#include <mutex>
#include <span>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    class AssetStream final : public IByteSource
    {
    public:
        AssetStream() = default;
        AssetStream(const AssetStream&) = delete;
        AssetStream(AssetStream&&) = delete;
        AssetStream& operator=(const AssetStream&) = delete;
        AssetStream& operator=(AssetStream&&) = delete;
        ~AssetStream() override;

        /// @brief Opens a file. Until StartBuffering, Read waits for the disc or card
        /// @return false when there is no such file
        bool Open(std::string_view name);

        /// @brief Closes the file and gives its memory back. It never waits, not even while the drive is open
        void Close();
        bool IsOpen() const;

        /// @brief Starts reading ahead from where Read is now. From then on Read gives what is there and never waits
        /// @param bytesPerSecond How many bytes one second of playing takes
        /// @return false when there is no memory left
        bool StartBuffering(const uSize bytesPerSecond);

        /// @brief Whether enough is there to start playing. It takes a moment after StartBuffering and after a Seek
        bool IsReady() const override;

        /// @brief Whether the last try to read failed, as without the card. It tries again by itself
        bool HasFailed() const;

        uSize Read(std::span<u8> bytes) override;
        bool Seek(const uSize position) override;
        void ExpectJump(const uSize from, const uSize to) override;
        uSize GetSize() const override;

    private:
        struct File; //shared with the thread, which may still read while the stream closes. Known to AssetStream.cpp only

        static constexpr uSize _stackSize { 16 * 1024 };
        static constexpr u32
            _threadPriority { 80 }, //above the app's own 64. A thread waits for the disc without taking any time
            _urgentMilliseconds { 1000 }, //a stream with less is read before all others
            _retryMilliseconds { 1000 },
            _cardPauseMicroseconds { 1000 }, //after each part of a card until there is enough to play
            _calmCardPauseMicroseconds { 16'000 }; //and then. The processor reads cards itself, so the app gets the time in between

        static inline std::mutex _mutex {}; //for everything in the files below
        static inline std::condition_variable _wake {};
        static inline std::vector<std::shared_ptr<File>> _files {}; //those the thread reads ahead
        static inline bool
            _hasNews { false },
            _isThreadRunning { false };

        std::shared_ptr<File> _file {};

        /// @brief Waits for the disc or card, before the thread reads ahead
        static uSize readDirectly(File& file, std::span<u8> bytes);

        static bool startThread();
        static void* run(void*);

        /// @brief The stream to read for next. Empty when none needs anything
        /// @param last The one it read for last. It stays with that one, so the laser doesn't jump
        static std::shared_ptr<File> chooseFile(const std::shared_ptr<File>& last);
        static void wake();
    };
}