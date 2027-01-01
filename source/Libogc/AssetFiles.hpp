/* The app's files on a console by the same names as on the desktop. They are built into the program (EmbeddedFiles) or lie
   beside it on the disc (DiscFiles). fopen, std::ifstream and std::filesystem find both. They can only be read
*/
#pragma once
#include "AlignedMemory.hpp"
#include "DiscFileTable.hpp"
#include "IncludeHelper.hpp"
#include <span>
#include <string>
#include <string_view>
#include <sys/iosupport.h>

namespace RetroFuturaGUI
{
    /// @brief The app whose files lie beside it, so another disc isn't taken for its own
    struct AssetOwner
    {
        const char
            * _Name { nullptr },
            * _Identifier { nullptr }, //such as com.example.myapp
            * _Version { nullptr };
    };

    /// @brief A file's bytes, on a multiple of 32 in memory. Its memory is empty for a file built into the program
    struct LoadedFile
    {
        std::span<const u8> _Bytes {};
        AlignedMemory _Memory { nullptr };
    };

    class AssetFiles final
    {
    public:
        static constexpr uSize _MaxPathLength { DiscFileTable::_MaxPathLength }; //bytes. Longer names aren't looked for

        /// @brief Says that the app has files beside it. The code Roux has CMake write calls it before main. Its strings must outlive the program
        /// @return true, for the static variable it starts
        static bool ExpectBesideApp(const AssetOwner& owner);

        /// @brief Has a file name without a device in front look among the files. Surface::InitPlatform calls it
        static void Mount();

        /// @brief Looks for the files beside the app, unless they were found already or the app has none
        /// @return false when they are missing. It may be called again then, such as after a disc was put in
        static bool FindBesideApp();

        /// @brief The app from ExpectBesideApp
        static const AssetOwner& GetOwner();

        /// @brief Returns a file's bytes. One in the program stays where it lies, others are read into memory. Any thread may call it
        /// @param ending What Roux added to the name when it converted the file, such as .gx. Only files beside the app have it
        /// @return Empty when there is no such file, or no memory left for it
        static LoadedFile Load(std::string_view name, std::string_view ending = {});

        /// @brief Whether there is such a file, without reading it
        static bool Exists(std::string_view name, std::string_view ending = {});

    private:
        /// @brief What newlib keeps per open file
        struct OpenFile
        {
            const u8* _Bytes { nullptr }; //nullptr for a file on the disc
            DiscFileTable::File _DiscFile {};
            uSize
                _Size { 0 },
                _Position { 0 };
        };

        static constexpr uSize _keptMemory { 512 * 1024 }; //stays free after a file is read for everything else

        static inline AssetOwner _owner {};
        static inline bool _areBesideApp { false };

        /// @brief The name without device, slashes and ./ in front. Empty when it's too long, leads out of its folder or has control characters
        static std::string_view tidyName(std::string_view name);

        /// @brief The file beside the app
        static std::optional<DiscFileTable::File> findBeside(std::string_view tidiedName, std::string_view ending);

        /// @brief Finds a file wherever it is. false when there is none
        static bool find(std::string_view name, OpenFile& file);

        /// @brief Whether Assets/App.txt on the disc names this app
        static bool isOwnDisc();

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