/* The files built into the program (cmake/EmbedAssets.cmake). AssetFiles opens them by name like files on a disc
*/
#pragma once
#include "IncludeHelper.hpp"
#include <optional>
#include <span>
#include <string_view>
#include <vector>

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

        /// @brief Returns the bytes of the file with exactly this name, on a multiple of 32 in memory. Nothing when there is none
        static std::optional<std::span<const u8>> Find(std::string_view name);

    private:
        /// @brief The files added so far. In a function, as they are added before other static objects may be ready
        static std::vector<EmbeddedFile>& getFiles();
    };
}
