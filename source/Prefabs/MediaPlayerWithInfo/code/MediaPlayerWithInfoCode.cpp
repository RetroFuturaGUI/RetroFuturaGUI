#include "MediaPlayerWithInfoCode.hpp"
#include "AudioMetadataReader.hpp"
#include "MediaPlayerCode.hpp"
#include "VideoMetadata.hpp"
#include "VideoStill.hpp"
#include <filesystem>
#include <span>

void RetroFuturaGUI::Prefabs::MediaPlayerWithInfoCode::Initialize()
{
    Prefab* player { _widgets._Player._Prefab.Get() };

    if(!player)
        return;

    MediaPlayerCode* code { player->GetCode<MediaPlayerCode>() };

    if(!code)
        return;

    //The player's code goes with the player, a widget of this prefab, so it only calls this code while the prefab is there
    code->Connect_OnFileOpened([this, code]() { showFile(code->GetOpenPath()); }, false);
    showCoverArt(std::nullopt);
    showDetails({});
}

void RetroFuturaGUI::Prefabs::MediaPlayerWithInfoCode::showFile(const std::string& path)
{
    const std::optional<AudioMetadata> audio { AudioMetadataReader::Read(path) };
    const std::optional<VideoMetadata> video { ReadVideoMetadata(path) };
    std::string title { getFileTitle(path) };

    if(video && !video->_Title.empty())
        title = video->_Title;

    if(audio && !audio->_Title.empty())
        title = audio->_Title;

    showTitle(title);
    showDetails(MediaPreview::GetFullDetails(audio, video));
    showCoverArt(video ? std::nullopt : audio);
}

void RetroFuturaGUI::Prefabs::MediaPlayerWithInfoCode::showCoverArt(const std::optional<AudioMetadata>& audio)
{
    if(!_widgets._Info)
        return;

    if(!_widgets._CoverArt)
        return;

    std::optional<DecodedImage> picture {};

    if(audio && CoverArtCodec::None != audio->_CoverArtCodec)
        picture = DecodeCoverArt(std::span<const u8>(audio->_CoverArt), audio->_CoverArtCodec, _coverArtSide, true);

    _widgets._Info->ShowWidget(_widgets._CoverArt->GetName(), picture.has_value());

    if(!picture)
    {
        _widgets._CoverArt->ClearImage();
        return;
    }

    _widgets._CoverArt->SetImage(std::move(*picture));
}

void RetroFuturaGUI::Prefabs::MediaPlayerWithInfoCode::showDetails(const MediaDetails& details)
{
    if(!_widgets._Details)
        return;

    using TrackDefinition = Table::TrackDefinition;
    using TrackSizing = Table::TrackSizing;
    const std::vector<TrackDefinition>
        rowDefinition(details.size(), TrackDefinition { ._Sizing = TrackSizing::Fixed, ._Value = _detailRowHeight }),
        columnDefinition
        {
            TrackDefinition { ._Sizing = TrackSizing::Star, ._Value = 0.4f }, //the field
            TrackDefinition { ._Sizing = TrackSizing::Star, ._Value = 0.6f }  //its value
        };
    _widgets._Details->SetTrackDefinitions(rowDefinition, columnDefinition);
    _widgets._Details->SetTrackReadOnly(0, true);
    _widgets._Details->SetTrackReadOnly(1, true);

    for(uSize row = 0; row < details.size(); ++row)
    {
        _widgets._Details->SetValue(details[row].first, TrackIndex { ._Row = row, ._Column = 0, ._Layer = 0 }, false);
        _widgets._Details->SetValue(details[row].second, TrackIndex { ._Row = row, ._Column = 1, ._Layer = 0 }, false);
    }

    _widgets._Details->SetScrollPosition(glm::vec2(0.0f)); //a new file's details start at the top
}

void RetroFuturaGUI::Prefabs::MediaPlayerWithInfoCode::showTitle(std::string_view title)
{
    if(!_widgets._TrackTitle)
        return;

    _widgets._TrackTitle->GetText().SetString(title, false);
}

std::string RetroFuturaGUI::Prefabs::MediaPlayerWithInfoCode::getFileTitle(const std::string& path)
{
    const std::u8string stem { std::filesystem::path(std::u8string(path.begin(), path.end())).stem().u8string() };
    return std::string(stem.begin(), stem.end());
}