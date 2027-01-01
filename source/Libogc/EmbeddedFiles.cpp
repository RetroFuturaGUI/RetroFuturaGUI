#include "EmbeddedFiles.hpp"
#include <algorithm>

bool RetroFuturaGUI::EmbeddedFiles::Add(std::span<const EmbeddedFile> files)
{
    getFiles().insert(getFiles().end(), files.begin(), files.end());
    return true;
}

std::optional<std::span<const u8>> RetroFuturaGUI::EmbeddedFiles::Find(std::string_view name)
{
    const auto found { std::ranges::find_if(getFiles(), [name](const EmbeddedFile& file) { return name == file._Name; }) };

    if(getFiles().end() == found)
        return std::nullopt;

    return std::span<const u8> { found->_Start, found->_End };
}

std::vector<RetroFuturaGUI::EmbeddedFile>& RetroFuturaGUI::EmbeddedFiles::getFiles()
{
    static std::vector<EmbeddedFile> files {};
    return files;
}
