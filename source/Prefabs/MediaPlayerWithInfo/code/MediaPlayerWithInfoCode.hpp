#pragma once
#include "MediaPlayerWithInfoCode_p.hpp"
#include "AudioMetadata.hpp"
#include "MediaPreview.hpp"
#include <optional>
#include <string>
#include <string_view>

namespace RetroFuturaGUI::Prefabs
{
    class MediaPlayerWithInfoCode final : public MediaPlayerWithInfoCode_p
    {
    public:
        explicit MediaPlayerWithInfoCode(const MediaPlayerWithInfo& widgets) : MediaPlayerWithInfoCode_p(widgets) {}

    privateSlots:
        void Initialize() override;

    private:
        /// @brief Reads the file and shows its title, its details and its cover art
        void showFile(const std::string& path);

        /// @brief Shows the song's cover art, or hides the picture when there is none
        void showCoverArt(const std::optional<AudioMetadata>& audio);

        /// @brief Lists the details in the Details table, one field a row
        void showDetails(const MediaDetails& details);

        void showTitle(std::string_view title);

        /// @brief The file's name without its folder and extension, UTF-8
        static std::string getFileTitle(const std::string& path);

        static constexpr i32 _coverArtSide { 512 }; //pixels the cover art is decoded at, at most
        static constexpr f32 _detailRowHeight { 26.0f }; //pixels
    };
}