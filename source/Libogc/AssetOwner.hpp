/* The app whose files lie beside it. Assets/App.txt names it there, so another app's disc or folder isn't taken for its own
*/
#pragma once
#include "IncludeHelper.hpp"
#include <string_view>

namespace RetroFuturaGUI
{
    struct AssetOwner
    {
        /// @brief What an App.txt says about the files around it
        enum class Match : u32
        {
            None, //another app's
            OtherVersion,
            SameVersion
        };

        static constexpr uSize _MaxFileSize { 512 }; //bytes of App.txt that are read

        const char
            * _Name { nullptr },
            * _Identifier { nullptr }, //such as com.example.myapp
            * _Version { nullptr };

        /// @brief Compares the text of an App.txt with this app. The identifier is in the first line, the version in the second
        Match Compare(std::string_view text) const;
    };
}