/* The app's files on an SD card, in the folder Assets/App.txt names as its own. libogc's driver reads the card and libfat its
   folders. The card is only ever read, never written
*/
#pragma once
#include "AssetOwner.hpp"
#include "IncludeHelper.hpp"
#include <array>
#include <ogc/disc_io.h>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace RetroFuturaGUI
{
    class CardFiles final
    {
    public:
        static constexpr uSize _MaxPathLength { 128 }; //bytes, without the app's folder

        /// @brief Looks for the app's folder on every card. May be called again when it failed, such as after a card was put in
        /// @return What was found. A folder of the same version is taken before one of another on the same card
        static AssetOwner::Match Open(const AssetOwner& owner);

        /// @brief Returns a file's size in bytes. Nothing when there is no such file, or before Open found the app
        static std::optional<uSize> FindSize(std::string_view path);

        /// @brief Reads a whole file into memory as large as FindSize said
        static bool ReadWhole(std::string_view path, std::span<u8> memory);

        /// @brief Opens a file to read it in parts
        /// @return The open file for read, lseek and close. -1 when there is none
        static int OpenFile(std::string_view path);

    private:
        static constexpr const char* _deviceName { "appcard" }; //libfat appends a number for a second partition
        static constexpr uSize
            _maxLoaderPathLength { 256 },
            _maxAppFolderCount { 256 }; //how many folders in apps/ are looked into
        static constexpr u32
            _maxPartitionCount { 4 },
            _cachePageCount { 32 }, //many small pages, as looking through folders jumps around
            _cachePageSectorCount { 4 }; //of 512 bytes
        static const std::array<DISC_INTERFACE, 1> _readers;

        static inline std::string _folder {}; //with the device in front and a slash at its end. Empty until the app was found

        /// @brief Looks for the app in all places of one partition
        /// @param root Such as appcard:/
        static AssetOwner::Match findFolder(const AssetOwner& owner, const std::string& root);

        /// @brief Looks for the app in one folder and keeps the folder when it's the best so far
        /// @param folder With a slash at its end
        static void tryFolder(const AssetOwner& owner, const std::string& folder, AssetOwner::Match& best);

        /// @brief The folder the program was started from, when the loader passed its path. With a slash at its end, without a device
        static std::string loaderFolder();

        static void unmount();
        static std::string partitionDevice(const u32 partition);

        //A reader's driver from libogc, made to write nothing. libfat takes functions without any parameter for the reader
        template<const DISC_INTERFACE& driver>
        static constexpr DISC_INTERFACE makeReader();

        /// @brief Starts the card from scratch. The driver alone wouldn't notice another card
        template<const DISC_INTERFACE& driver>
        static bool startCard();

        /// @brief Reads from the card. When that fails it starts the card again and tries once more
        template<const DISC_INTERFACE& driver>
        static bool readCard(sec_t firstSector, sec_t sectorCount, void* memory);

        static bool refuseWriting(sec_t firstSector, sec_t sectorCount, const void* memory);
    };
}