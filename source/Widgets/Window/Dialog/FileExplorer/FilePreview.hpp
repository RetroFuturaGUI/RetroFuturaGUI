#pragma once
#include "FileExplorer.hpp"
#include "IsolatedDecoder.hpp"
#include "StillCache.hpp"
#include "Texture.hpp"
#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace RetroFuturaGUI
{
    class Image;
    class Slider;
    class Video;

    /// @brief The explorer's preview pane beside the list: a picture - an image, a song's cover art, or a video's frame from
    ///        10% in, for royalty-free codecs only - over a row kept for playback controls, and the selection's details below.
    ///        Files are read and decoded off the main thread, by the decoder helper's process when it's there; what arrives shows
    ///        from Update. The selected video stays open and paused, the groundwork for playing it here later - opened only once
    ///        the helper decoded its frame without crashing.
    class FileExplorer::FilePreview
    {
    public:
        /// @brief What the pane shows. A song and a video are kinds of their own, apart from their pictures, so a player can
        ///        take over from them later.
        enum class Kind : u32
        {
            None,   //nothing selected
            Image,
            Audio,
            Video,
            Folder,
            Several,
            Other   //a file without a picture: details only
        };

        /// @brief Builds the pane into a cell of the explorer's Lasagna, the image's or the media's kinds only when their flags
        ///        are set.
        /// @param stills The video stills shared with the thumbnails, nullptr for none
        FilePreview(ViewHost& host, Lasagna& lasagna, const ViewCell& cell, const glm::vec2& windowSize, const ViewFont& font, const FileExplorerFlags flags, std::shared_ptr<StillCache> stills);
        FilePreview() = delete;
        FilePreview(const FilePreview&) = delete;
        FilePreview(FilePreview&&) = delete;
        auto operator =(const FilePreview&) = delete;
        auto operator =(FilePreview&&) = delete;
        ~FilePreview() = default;

        /// @brief Returns whether every widget of the pane could be built.
        bool IsBuilt() const;

        /// @brief Shows the selected entries. The same file again, unchanged, keeps what shows. A cloud file that isn't on this
        ///        computer is previewed only when its provider downloads just what is read (the headers and a picture), which the
        ///        pane says meanwhile; one downloading whole files shows "Not on this computer" with the file's details
        void Show(const std::vector<Entry>& selection);

        /// @brief Runs each frame from the explorer's update: shows what finished loading.
        void Update();

        /// @brief Sets the font the details table's cells show, which their rows and key column are measured from
        void SetShownFont(const ViewFont& font);

        Kind GetKind() const;

    private:
        /// @brief What the worker reads for one file, all copies, so the job never touches the pane.
        struct Request
        {
            u64 _Generation { 0 };
            Kind _Kind { Kind::None };
            Entry _Entry {};
            i32 _PictureSide { 0 }; //the longest side a picture is decoded to
        };

        /// @brief What the worker hands back.
        struct Loaded
        {
            u64 _Generation { 0 };
            Kind _Kind { Kind::None };
            std::filesystem::path _Path {};
            std::optional<DecodedImage> _Picture {};
            std::vector<std::pair<std::string, std::string>> _Details {};
            std::string _Message {}; //shown in the picture's place: no cover art, a codec that isn't royalty-free
            bool _CanShowFrame { false }; //a video the decoder helper decoded a picture of, so it may be opened to play
        };

        /// @brief The media cell's layers; one shows at a time.
        enum class MediaLayer : u32
        {
            Picture,
            Frame,
            Message
        };

        /// @brief The worker's side: reads and decodes the file - an image, a song or a video through the decoder, in the decoder
        ///        helper's process when it's there - and writes out its details.
        static Loaded load(Request&& request, IsolatedDecoder& decoder, StillCache* stills, std::stop_token stop);

        /// @brief Reads a file's preview. A video whose still the thumbnails decoded already only has its details read, and a
        ///        still decoded here is kept for them.
        static MediaPreviewResult readMedia(const MediaKind kind, const Request& request, IsolatedDecoder& decoder, StillCache* stills);

        /// @brief The longest side the pane's pictures are decoded to.
        i32 getPictureSide() const;

        /// @brief Tells the shared stills the pane's picture size, so the thumbnails decode stills the pane can show
        void shareStillSide();

        /// @brief The main thread's side: shows what a job loaded, unless something else was selected since.
        void showLoaded(Loaded&& loaded);

        /// @brief Opens a video in the pane at 10% in, paused, on the main thread since the frame's texture is GL's. For playing it,
        ///        once the pane has its controls: its picture comes from the decoder helper without opening it here.
        void showFrame(const std::filesystem::path& path);
        void showMessage(std::string_view message);

        /// @brief Shows one of the media cell's layers and hides the others; none hides them all.
        void showLayer(const std::optional<MediaLayer> layer);
        void setDetails(const std::vector<std::pair<std::string, std::string>>& details);

        /// @brief Shows the details' scrollbar while their rows don't fit, taking its width from the table, and hides it again
        ///        once they do, the table then as wide as the pane
        void followDetailsOverflow();

        /// @brief Keeps the details and their slider in step, once a frame
        void followDetailsScroll();

        /// @brief Lets go of the open video, so nothing holds the file.
        void closeVideo();

        /// @brief The frame's widget, made the first time a video shows, since it opens an audio engine of its own.
        Video* frameWidget();

        /// @brief Has the worker load the request; a job stuck on a slow download is let go after a while.
        void post(Request&& request);

        static Kind kindOf(const Entry& entry, const FileExplorerFlags flags);

        /// @brief Name, size, modified and type, as every file has them.
        static std::vector<std::pair<std::string, std::string>> fileDetails(const Entry& entry);

        ViewHost& _host;
        Lasagna* _pane { nullptr };
        [[maybe_unused]] Lasagna* _media { nullptr };
        Image* _picture { nullptr };
        Video* _frame { nullptr };
        Label* _message { nullptr };
        Lasagna* _detailsArea { nullptr };
        Table* _details { nullptr };
        Slider* _detailsScroll { nullptr };
        std::unique_ptr<TableScrollBars> _detailsScrollBars;
        f32 _scrollBarShare { 0.0f };
        static constexpr f32 _collapsedShare { 0.0001f };
        ViewFont
            _font {}, //built-in font which scopes and flavors override
            _shownFont {}; //what the details' cells show, measured from
        std::vector<std::pair<std::string, std::string>> _shownDetails {}; //what the details table shows, set again when the font changes
        glm::vec3 _mediaSize { 0.0f };
        FileExplorerFlags _flags { FileExplorerFlags::SingleFile };
        Kind _kind { Kind::None };
        std::filesystem::path _shownPath {};
        std::filesystem::file_time_type _shownWriteTime {};
        uSize _shownCount { 0 };
        std::unique_ptr<BackgroundWork> _work { std::make_unique<BackgroundWork>(BackgroundWork::WhenDestroyed::LetJobFinish) }; //its jobs use only copies
        std::shared_ptr<IsolatedDecoder> _decoder { std::make_shared<IsolatedDecoder>() }; //the worker's own; a stuck job keeps the one it has
        std::shared_ptr<StillCache> _stills { nullptr }; //shared with the thumbnails; the jobs keep it alive
        std::chrono::steady_clock::time_point _lastPostAt {};
        u64 _generation { 0 };

        static constexpr std::chrono::milliseconds _jobPatience { 2000 }; //a job busy longer is stuck, a download say, and let go
        static constexpr f32 _keyColumnFontSizes { 4.5f }; //the key column's width: "Channels", the longest key, fits
        static constexpr i32 _minimumPictureSide { 512 };
        inline static const AxisDefinition _axis
        {
            ._RowDefinition = { 0.47f, 0.08f, 0.45f }, //picture, the playback controls' row, details
            ._ColumnDefinition = { 1.0f },
            ._LayerDefinition = { 1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f } //the picture, the video's frame, a message
        };
    };
}