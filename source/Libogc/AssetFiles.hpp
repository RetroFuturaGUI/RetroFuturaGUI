/* The app's files on a console by the same names as on the desktop. They are built into the program (EmbeddedFiles) or lie
   beside it on an SD card (CardFiles) or the disc (DiscFiles). fopen, std::ifstream and std::filesystem find them all. They can only be read
*/
#pragma once
#include "AlignedMemory.hpp"
#include "AssetOwner.hpp"
#include "DiscFileTable.hpp"
#include "IncludeHelper.hpp"
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <sys/iosupport.h>

namespace RetroFuturaGUI
{
    /// @brief A file's bytes, on a multiple of 32 in memory. Its memory is empty for a file built into the program
    struct LoadedFile
    {
        std::span<const u8> _Bytes {};
        AlignedMemory _Memory { nullptr };
    };

    class AssetFiles final
    {
    public:
        enum class Place : u32
        {
            None,
            Program,
            Card,
            Disc
        };

        /// @brief Where a file lies for reading it in parts
        struct FoundFile
        {
            Place _Place { Place::None };
            std::span<const u8> _Bytes {}; //of one in the program
            DiscFileTable::File _DiscFile {};
            std::string _CardPath {}; //for CardFiles::OpenFile
            uSize _Size { 0 };
        };

        static constexpr uSize _MaxPathLength { DiscFileTable::_MaxPathLength }; //bytes. Longer names aren't looked for

        /// @brief Says that the app has files beside it. The code Roux has CMake write calls it before main. Its strings must outlive the program
        /// @return true, for the static variable it starts
        static bool ExpectBesideApp(const AssetOwner& owner);

        /// @brief Has a file name without a device in front look among the files. Surface::InitPlatform calls it
        static void Mount();

        /// @brief Looks for the files beside the app, unless they were found already or the app has none
        /// @return false when they are missing. It may be called again then, such as after a disc or card was put in
        static bool FindBesideApp();

        /// @brief The app from ExpectBesideApp
        static const AssetOwner& GetOwner();

        /// @brief Returns a file's bytes. One in the program stays where it lies, others are read into memory. Any thread may call it
        /// @param ending What Roux added to the name when it converted the file, such as .gx. Only files beside the app have it
        /// @return Empty when there is no such file, or no memory left for it
        static LoadedFile Load(std::string_view name, std::string_view ending = {});

        /// @brief Whether there is such a file, without reading it
        static bool Exists(std::string_view name, std::string_view ending = {});

        /// @brief Finds a file to read it in parts as AssetStream does
        static std::optional<FoundFile> Find(std::string_view name);

    private:
        /// @brief What newlib keeps per open file
        struct OpenFile
        {
            const u8* _Bytes { nullptr }; //nullptr for a file beside the app
            DiscFileTable::File _DiscFile {};
            int _CardFile { -1 }; //from CardFiles::OpenFile. -1 for any other
            uSize
                _Size { 0 },
                _Position { 0 };
        };

        static constexpr uSize _keptMemory { 512 * 1024 }; //stays free after a file is read for everything else

        static inline AssetOwner _owner {};
        static inline Place _besideApp { Place::None };

        /// @brief The name without device, slashes and ./ in front. Empty when it's too long, leads out of its folder or has characters no file name has
        static std::string_view tidyName(std::string_view name);

        /// @brief Finds a file beside the app without opening it. false when there is none
        /// @param path With the ending Roux added
        static bool findBeside(const std::string& path, OpenFile& file);

        /// @brief Finds a file wherever it is without opening it. false when there is none
        static bool find(std::string_view name, OpenFile& file);

        /// @brief Looks for the files in one place and keeps the place when they are there
        static bool isBesideApp(const Place place);

        /// @brief What Assets/App.txt on the disc says about this app
        static AssetOwner::Match compareDisc();

        //newlib's calls for a device, as <sys/iosupport.h> declares them. A failed one sets reent's error and returns -1
        static int open(_reent* reent, void* openFile, const char* path, int flags, int mode);
        static int close(_reent* reent, void* openFile);
        static ssize_t read(_reent* reent, void* openFile, char* bytes, size_t length);
        static off_t seek(_reent* reent, void* openFile, off_t offset, int direction);
        static int describeOpen(_reent* reent, void* openFile, struct stat* description);
        static int describe(_reent* reent, const char* path, struct stat* description);
        static void describeFile(const uSize size, struct stat* description);

        static const devoptab_t _device;
    };
}