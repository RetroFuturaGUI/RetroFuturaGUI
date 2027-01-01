/* The list of files on a GameCube disc. Discs can be changed by anyone, so Open checks all of it before anything is looked up.
   It uses nothing of the console so it can be tested on a computer
*/
#pragma once
#include "IncludeHelper.hpp"
#include <optional>
#include <span>
#include <string_view>

namespace RetroFuturaGUI
{
    class DiscFileTable final
    {
    public:
        struct File
        {
            u32
                _Place { 0 }, //in bytes from the start of the disc (multiple of 4)
                _Size { 0 };
        };

        static constexpr uSize
            _MaxPathLength { 128 },
            _MaxTableSize { 512 * 1024 };
        static constexpr u32 _DiscSize { 1'459'978'240 };

        /// @brief Takes a file table as it lies on the disc
        /// @return false when anything in it is damaged. Then it holds no files
        bool Open(std::span<const u8> table);

        /// @brief Finds a file by its path, such as Assets/Images/Logo.png.gx. Upper and lower case differ
        std::optional<File> Find(std::string_view path) const;

    private:
        /// @brief A folder being checked, where its entries end and how long the path up to them is
        struct OpenFolder
        {
            u32
                _Index { 0 },
                _End { 0 };
            uSize _PathLength { 0 };
        };

        //An entry has three numbers. The kind in the first byte and the place of its name, then two that depend on the kind
        static constexpr uSize _entrySize { 12 };
        static constexpr u32
            _folderKind { 1 },
            _maxDepth { 16 };

        std::span<const u8> _table {};
        u32 _entryCount { 0 };

        /// @brief Checks every entry once in order
        bool areEntriesIntact() const;

        /// @brief The name of an entry. Empty when it's too long, runs out of the table or has characters no file name has
        std::string_view readName(const u32 entry) const;
        bool isFolder(const u32 entry) const;
        u32 readNumber(const u32 entry, const uSize number) const;
    };
}