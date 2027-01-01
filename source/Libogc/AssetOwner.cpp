#include "AssetOwner.hpp"

RetroFuturaGUI::AssetOwner::Match RetroFuturaGUI::AssetOwner::Compare(std::string_view text) const
{
    if(!_Identifier)
        return Match::None;

    const uSize lineEnd { text.find('\n') };

    if(_Identifier != text.substr(0, lineEnd))
        return Match::None;

    text.remove_prefix(std::string_view::npos == lineEnd ? text.size() : lineEnd + 1);
    return !_Version || _Version == text.substr(0, text.find('\n')) ? Match::SameVersion : Match::OtherVersion;
}