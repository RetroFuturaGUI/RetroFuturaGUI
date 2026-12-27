/* The files built into the program (cmake/EmbedAssets.cmake), which open by name like files on a disc: fopen, std::ifstream
   and std::filesystem find them. They can only be read.
*/
#pragma once
#include "IncludeHelper.hpp"
#include <span>
#include <string_view>
#include <vector>
#include <sys/iosupport.h>

namespace RetroFuturaGUI
{
    /// @brief A file built into the program: its bytes run from _Start up to _End
    struct EmbeddedFile
    {
        const char* _Name { nullptr }; //with its folders, such as Assets/Fonts/Title.txt
        const u8
            * _Start { nullptr },
            * _End { nullptr };
    };

    class EmbeddedFiles final
    {
    public:
        /// @brief Adds files, which must outlive the program's use of them. The code rfg_embed_assets writes calls it before main
        /// @return true, for the static variable it starts
        static bool Add(std::span<const EmbeddedFile> files);

        /// @brief Has a file name without a device in front look among the files. Surface::InitPlatform calls it
        static void Mount();

        /// @brief Returns the bytes of the file with the name, on a multiple of 32 in memory. Empty when there is none
        static std::span<const u8> GetBytes(std::string_view name);

    private:
        /// @brief What newlib keeps per open file
        struct OpenFile
        {
            const EmbeddedFile* _File { nullptr };
            uSize _Position { 0 };
        };

        /// @brief The files added so far. In a function, as they are added before other static objects may be ready
        static std::vector<EmbeddedFile>& getFiles();

        /// @brief The file with the name, whatever device, slashes or ./ stand in front of it. nullptr when there is none
        static const EmbeddedFile* find(std::string_view name);

        static uSize getSize(const EmbeddedFile& file);

        //newlib's calls for a device, as <sys/iosupport.h> declares them. A failed one sets reent's error and returns -1
        static int open(_reent* reent, void* openFile, const char* path, int flags, int mode);
        static int close(_reent* reent, void* openFile);
        static ssize_t read(_reent* reent, void* openFile, char* bytes, size_t length);
        static off_t seek(_reent* reent, void* openFile, off_t offset, int direction);
        static int describeOpen(_reent* reent, void* openFile, struct stat* description);
        static int describe(_reent* reent, const char* path, struct stat* description);
        static void describeFile(const EmbeddedFile& file, struct stat* description);

        static const devoptab_t _device;
    };
}
