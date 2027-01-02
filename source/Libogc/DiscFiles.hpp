/* The files on the GameCube disc in the drive. They are found through the disc's header, so it doesn't matter whether the
   console started the program from the disc or something else did
*/
#pragma once
#include "AlignedMemory.hpp"
#include "DiscFileTable.hpp"
#include "IncludeHelper.hpp"
#include <gccore.h>
#include <mutex>
#include <span>
#include <string_view>

namespace RetroFuturaGUI
{
    class DiscFiles final
    {
    public:
        /// @brief The right to read. Everyone else waits while it's held, so what is read in a row stays in a row for the laser.
        using Turn = std::unique_lock<std::mutex>;

        /// @brief Whether the console started the program from a disc. It says so without touching the drive
        static bool HasStartedProgram();

        /// @brief Reads the disc's list of files. May be called again when it failed, such as after a disc was put in
        /// @return false when there is no disc, no GameCube disc or a damaged one
        static bool Open();

        /// @brief Finds a file by its path. Nothing before Open succeeded
        static std::optional<DiscFileTable::File> Find(std::string_view path);

        /// @brief Reads a whole file. It waits while the drive is open. It reads in parts, so music can be read in between.
        /// @param memory Lies on a multiple of 32 and has room for the file's size rounded up to one
        static bool ReadWhole(const DiscFileTable::File& file, u8* memory);

        /// @brief Reads a part of a file into any memory. It keeps what it read last, so small parts in a row are fast
        /// @return How many bytes it read, fewer at the file's end. -1 when the drive couldn't read
        static ssize_t Read(const DiscFileTable::File& file, const uSize position, std::span<u8> bytes);

        /// @brief Waits for the others to finish the part they read
        static Turn TakeTurn();

        /// @brief Reads a part of a file straight into memory. It waits while the drive is open
        /// @param position A multiple of 4
        /// @param memory Lies on a multiple of 32 and has room for the size rounded up to one
        static bool ReadPart(const Turn& turn, const DiscFileTable::File& file, const uSize position, std::span<u8> memory);

    private:
        static constexpr uSize
            _headerSize { 0x440 },
            _markOffset { 0x1C }, //what makes it a GameCube disc
            _tablePlaceOffset { 0x424 },
            _tableSizeOffset { 0x428 },
            _blockSize { 0x4000 }, //what Read reads at once
            _wholePartSize { 0x10000 }; //what ReadWhole reads at once
        static constexpr u32
            _discMark { 0xC2339F3D },
            _waitMilliseconds { 10'000 }, //until the drive counts as empty
            _resetMicroseconds { 1'150'000 }, //what the drive needs to start over, as long as libogc's mount waits
            _discIdAddress { 0x80000000 }; //where the console keeps the first bytes of the disc in it. libogc compares with it

        static inline std::mutex _mutex {}; //the loading thread reads too
        static inline dvdcmdblk
            _command {},
            _mountCommand {};
        static inline bool
            _isMounting { false },
            _isMounted { false };
        static inline AlignedMemory
            _header { nullptr },
            _tableMemory { nullptr },
            _block { nullptr };
        static inline DiscFileTable _table {};
        static inline u32 _blockPlace { 0 }; //on disc
        static inline uSize _blockLength { 0 }; //0 when it holds nothing

        /// @brief Starts the drive without waiting forever for a disc. It reads nothing before that
        static bool mount();

        /// @brief Reads whole blocks of 32 bytes
        static bool read(u8* memory, const uSize length, const u32 place);

        static u32 readNumber(const uSize offset);
    };
}