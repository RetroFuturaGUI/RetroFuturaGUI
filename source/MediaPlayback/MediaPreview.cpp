#include "MediaPreview.hpp"
#include "AudioMetadataReader.hpp"
#include "VideoMetadata.hpp"
#include "VideoStill.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <format>

RetroFuturaGUI::MediaPreviewResult RetroFuturaGUI::MediaPreview::ReadPreview(const MediaKind kind, std::string_view path, const i32 pictureSide)
{
    return readPreview(kind, path, pictureSide, VideoPicture::Decoded);
}

RetroFuturaGUI::MediaPreviewResult RetroFuturaGUI::MediaPreview::ReadPreviewDetails(const MediaKind kind, std::string_view path, const i32 pictureSide)
{
    return readPreview(kind, path, pictureSide, VideoPicture::LeftOut);
}

RetroFuturaGUI::MediaPreviewResult RetroFuturaGUI::MediaPreview::readPreview(const MediaKind kind, std::string_view path, const i32 pictureSide, const VideoPicture videoPicture)
{
    MediaPreviewResult result {};

    switch(kind)
    {
        case MediaKind::Image:
            result._Picture = Texture::DecodeFile(std::filesystem::path(std::u8string(path.begin(), path.end())), true, pictureSide);

            if(!result._Picture)
            {
                result._Message = "Cannot read this image";
                break;
            }

            addDetail(result._Details, "Pixels", std::format("{} x {}", result._Picture->_SourceResolution._X, result._Picture->_SourceResolution._Y));
        break;
        case MediaKind::Audio:
            if(!readAudio(path, pictureSide, result))
                result._Message = "Cannot read this file";
        break;
        case MediaKind::Video:
        {
            const std::optional<VideoMetadata> video { ReadVideoMetadata(path) };

            // A WebM or Matroska file may hold only sound (shown like a song)
            if(!video && readAudio(path, pictureSide, result))
                break;

            if(!video)
            {
                result._Message = "Cannot read this video";
                break;
            }

            addDetail(result._Details, "Title", video->_Title);
            addVideoDetails(result._Details, *video);

            //The same check decides the frame now and playing later
            if(!video->_VideoCodecIsAllowed)
            {
                result._Message = std::format("No preview:\n{} isn't royalty-free", CodecName(video->_VideoCodec));
                break;
            }

            if(VideoPicture::LeftOut == videoPicture)
                break; //the caller has the picture already

            //The pane shows this picture itself, so the program never decodes the file to show it; in the decoder helper a file that
            //crashes the decoder takes only the helper down
            result._Picture = DecodeVideoFrame(path, static_cast<i64>(video->_Seconds * 100.0), StillMoment::Keyframe, pictureSide, true); //10% in, in milliseconds
            result._CanShowFrame = result._Picture.has_value();

            if(!result._CanShowFrame)
                result._Message = "Can't show this video";
        }
        break;
    }

    return result;
}

std::optional<RetroFuturaGUI::DecodedImage> RetroFuturaGUI::MediaPreview::ReadThumbnail(const MediaKind kind, std::string_view path, const i32 pictureSide)
{
    switch(kind)
    {
        case MediaKind::Image:
            return Texture::DecodeFile(std::filesystem::path(std::u8string(path.begin(), path.end())), true, pictureSide);
        case MediaKind::Audio:
            return readCoverArt(path, pictureSide);
        case MediaKind::Video:
        {
            const std::optional<VideoMetadata> video { ReadVideoMetadata(path) };

            // A WebM or Matroska file may hold only sound and a song's cover art
            if(!video)
                return readCoverArt(path, pictureSide);

            if(!video->_VideoCodecIsAllowed)
                return std::nullopt;

            return DecodeVideoFrame(path, static_cast<i64>(video->_Seconds * 100.0), StillMoment::Keyframe, pictureSide, true); //10% in, in milliseconds
        }
    }

    return std::nullopt;
}

bool RetroFuturaGUI::MediaPreview::readAudio(std::string_view path, const i32 pictureSide, MediaPreviewResult& result)
{
    const std::optional<AudioMetadata> audio { AudioMetadataReader::Read(path) };

    if(!audio)
        return false;

    MediaDetails& details { result._Details };
    addDetail(details, "Title", audio->_Title);
    addDetail(details, "Artist", audio->_Artist);
    addDetail(details, "Album", audio->_Album);
    addDetail(details, "Length", 0.0 < audio->_Seconds ? FormatDuration(audio->_Seconds) : std::string {});
    addDetail(details, "Date", audio->_Date);
    addDetail(details, "Genre", audio->_Genre);
    addDetail(details, "Track", audio->_Track);
    addDetail(details, "Format", formatAudioFormat(*audio));
    addDetail(details, "Sample rate", formatSampleRate(audio->_SampleRate));
    addDetail(details, "Channels", 0 < audio->_Channels ? std::to_string(audio->_Channels) : std::string {});
    addDetail(details, "Bit rate", formatBitRate(audio->_BitRate));

    if(!audio->_CoverArt.empty())
        result._Picture = DecodeCoverArt(audio->_CoverArt, audio->_CoverArtCodec, pictureSide, true);

    if(!result._Picture)
        result._Message = "No cover art";

    return true;
}

std::optional<RetroFuturaGUI::DecodedImage> RetroFuturaGUI::MediaPreview::readCoverArt(std::string_view path, const i32 pictureSide)
{
    const std::optional<AudioMetadata> audio { AudioMetadataReader::Read(path) };

    if(!audio || audio->_CoverArt.empty())
        return std::nullopt;

    return DecodeCoverArt(audio->_CoverArt, audio->_CoverArtCodec, pictureSide, true);
}

RetroFuturaGUI::MediaDetails RetroFuturaGUI::MediaPreview::GetFullDetails(const std::optional<AudioMetadata>& audio, const std::optional<VideoMetadata>& video)
{
    MediaDetails details {};

    if(audio)
        addTagDetails(details, *audio);
    else if(video)
        addDetail(details, "Title", video->_Title);

    if(video)
        addVideoDetails(details, *video);
    else if(audio)
        addAudioDetails(details, *audio);

    if(audio)
        addOtherTags(details, *audio);

    return details;
}

void RetroFuturaGUI::MediaPreview::addTagDetails(MediaDetails& details, const AudioMetadata& audio)
{
    addDetail(details, "Title", audio._Title);
    addDetail(details, "Artist", audio._Artist);
    addDetail(details, "Album artist", audio._AlbumArtist);
    addDetail(details, "Album", audio._Album);
    addDetail(details, "Composer", audio._Composer);
    addDetail(details, "Genre", audio._Genre);
    addDetail(details, "Date", audio._Date);
    addDetail(details, "Track", audio._Track);
    addDetail(details, "Disc", audio._Disc);
    addDetail(details, "Comment", audio._Comment);
}

void RetroFuturaGUI::MediaPreview::addAudioDetails(MediaDetails& details, const AudioMetadata& audio)
{
    std::string channels { 0 < audio._Channels ? std::to_string(audio._Channels) : std::string {} };

    if(!channels.empty() && !audio._ChannelLayout.empty())
        channels += std::format(" ({})", audio._ChannelLayout);

    std::string length { 0.0 < audio._Seconds ? FormatDuration(audio._Seconds) : std::string {} };

    if(!length.empty() && audio._DurationIsEstimate)
        length = "about " + length;

    addDetail(details, "Length", std::move(length));
    addDetail(details, "Format", formatAudioFormat(audio));
    addDetail(details, "Codec", CodecName(audio._Codec));
    addDetail(details, "Sample rate", formatSampleRate(audio._SampleRate));
    addDetail(details, "Bit depth", 0 < audio._BitsPerSample ? std::format("{} bit", audio._BitsPerSample) : std::string {});
    addDetail(details, "Channels", std::move(channels));
    addDetail(details, "Bit rate", formatBitRate(audio._BitRate));

    if(CoverArtCodec::None != audio._CoverArtCodec)
        addDetail(details, "Cover art", std::format("{}, {} x {}", GetCoverArtCodecName(audio._CoverArtCodec), audio._CoverArtWidth, audio._CoverArtHeight));

    addDetail(details, "Chapters", audio._Chapters.empty() ? std::string {} : std::to_string(audio._Chapters.size()));

    if(audio._Loop)
        addDetail(details, "Loop", std::format("samples {} to {}", audio._Loop->_StartSample, audio._Loop->_EndSample));
}

void RetroFuturaGUI::MediaPreview::addVideoDetails(MediaDetails& details, const VideoMetadata& video)
{
    addDetail(details, "Length", 0.0 < video._Seconds ? FormatDuration(video._Seconds) : std::string {});
    addDetail(details, "Pixels", std::format("{} x {}", video._Width, video._Height));
    addDetail(details, "Frame rate", 0.0 < video._FramesPerSecond ? std::format("{:g} fps", std::round(video._FramesPerSecond * 1000.0) / 1000.0) : std::string {});
    addDetail(details, "Video", CodecName(video._VideoCodec));
    addDetail(details, "Audio", video._HasAudio ? std::format("{}, {:g} kHz, {} channels", CodecName(video._AudioCodec), video._SampleRate / 1000.0, video._Channels) : std::string("None"));
    addDetail(details, "Bit rate", formatBitRate(video._BitRate));
    addDetail(details, "Format", video._Container);
}

void RetroFuturaGUI::MediaPreview::addOtherTags(MediaDetails& details, const AudioMetadata& audio)
{
    //These are the fields addTagDetails shows already
    constexpr std::array<std::string_view, 10> shownKeys { "title", "artist", "album_artist", "album", "composer", "genre", "date", "track", "disc", "comment" };

    for(const auto& [key, value] : audio._Tags)
    {
        std::string lowerKey { key };
        std::ranges::transform(lowerKey, lowerKey.begin(), [](const unsigned char letter) { return static_cast<char>(std::tolower(letter)); });

        if(std::ranges::contains(shownKeys, lowerKey))
            continue;

        addDetail(details, key, value);
    }
}

std::string RetroFuturaGUI::MediaPreview::formatAudioFormat(const AudioMetadata& audio)
{
    const ModuleMetadata* module { std::get_if<ModuleMetadata>(&audio._Details) };

    if(module && !module->_TypeName.empty())
        return module->_TypeName;

    if(AudioFileFormat::Unknown == audio._Format)
        return CodecName(audio._Codec);

    return std::string(GetAudioFileFormatName(audio._Format));
}

std::string RetroFuturaGUI::MediaPreview::formatSampleRate(const u32 sampleRate)
{
    if(0 == sampleRate)
        return {};

    return std::format("{:g} kHz", sampleRate / 1000.0);
}

std::string RetroFuturaGUI::MediaPreview::formatBitRate(const i64 bitRate)
{
    if(0 >= bitRate)
        return {};

    return std::format("{} kbps", (bitRate + 500) / 1000);
}

void RetroFuturaGUI::MediaPreview::addDetail(MediaDetails& details, std::string_view key, std::string value)
{
    if(value.empty())
        return; //a field the file leaves empty isn't listed

    details.emplace_back(std::string(key), std::move(value));
}

std::string RetroFuturaGUI::MediaPreview::FormatDuration(const f64 seconds)
{
    const i64
        totalSeconds { static_cast<i64>(std::llround(seconds)) },
        hours { totalSeconds / 3600 },
        minutes { totalSeconds / 60 % 60 },
        rest { totalSeconds % 60 };

    if(0 < hours)
        return std::format("{}:{:02}:{:02}", hours, minutes, rest);

    return std::format("{}:{:02}", minutes, rest);
}

std::string RetroFuturaGUI::MediaPreview::CodecName(std::string_view ffmpegName)
{
    constexpr std::array<std::pair<std::string_view, std::string_view>, 20> names
    {{
        { "h264", "H.264" }, { "hevc", "HEVC" }, { "vvc", "VVC" }, { "vc1", "VC-1" }, { "mpeg4", "MPEG-4 Part 2" },
        { "mpeg2video", "MPEG-2" }, { "mpeg1video", "MPEG-1" }, { "vp8", "VP8" }, { "vp9", "VP9" }, { "av1", "AV1" },
        { "theora", "Theora" }, { "ffv1", "FFV1" }, { "mjpeg", "Motion JPEG" }, { "aac", "AAC" }, { "mp3", "MP3" },
        { "mp2", "MP2" }, { "opus", "Opus" }, { "vorbis", "Vorbis" }, { "flac", "FLAC" }, { "pcm_s16le", "PCM" }
    }};
    const auto known { std::find_if(names.begin(), names.end(), [ffmpegName](const auto& name) { return name.first == ffmpegName; }) };
    return names.end() != known ? std::string(known->second) : std::string(ffmpegName);
}