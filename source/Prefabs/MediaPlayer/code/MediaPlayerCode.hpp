#pragma once
#include "MediaPlayerCode_p.hpp"
#include "AudioPlayback.hpp"
#include "Signal.hpp"
#include <string>
#include <vector>

namespace RetroFuturaGUI
{
    class Scene;
}

namespace RetroFuturaGUI::Prefabs
{
    /// @brief The MediaPlayer prefab
    class MediaPlayerCode final : public MediaPlayerCode_p
    {
    public:
        explicit MediaPlayerCode(const MediaPlayer& widgets) : MediaPlayerCode_p(widgets) {}

        /// @brief Returns the UTF-8 path of the file open now, empty while none is, so a scene can read its metadata
        const std::string& GetOpenPath() const;

        /// @brief Connects a slot that runs once another file has opened and started to play: picked, or reached by Previous
        ///        and Next. Reach the code through the prefab: placed._Prefab->GetCode<MediaPlayerCode>()
        void Connect_OnFileOpened(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnFileOpened slot
        void Disconnect_OnFileOpened(const typename Signal<>::Slot& slot);

    privateSlots:
        void Initialize() override;
        void FollowPlayback() override;
        void OpenFiles() override;
        void PlayOrPause() override;
        void Stop() override;
        void Next() override;
        void Previous() override;

    private:
        /// @brief What plays the file open now
        enum class Playing : u32
        {
            Nothing,
            Video, // the Video, sound and picture
            Audio  // the code's AudioPlayback, with the spectrum on the screen
        };

        /// @brief Remembers the paths not remembered yet, after the others, then plays the first of them
        void takePaths(const std::vector<std::string>& paths);

        /// @brief Plays the remembered file at the index from its start
        /// @return false when there's no such file or neither the Video nor the AudioPlayback opens it
        bool playAt(const uSize index);

        /// @brief Plays the remembered file the given number of places on, going round at either end
        void stepBy(const i32 places);

        /// @brief Binds the spectrum to the AudioPlayback's bands, which change in place, so it keeps them once bound. Bound
        ///        with every audio file, as the device may be new
        void bindSpectrum();

        /// @brief Shows the Video while a video plays, else the spectrum unless the instance turned it off
        void showScreen();

        /// @brief Shows the icon of what a click on Play/Pause does
        void showPlaying(const bool isPlaying);

        /// @brief Shows the file's name and its place among the remembered ones, or the given text in their place
        void showTitle(const std::string& text);

        bool isPlaying() const;

        /// @brief The folder of the file open now, where the explorer starts. Empty, for the explorer's own start, without one
        std::string getStartPath() const;

        /// @brief The scene the prefab lies in, whose Aesthetic the explorer takes, or nullptr outside one
        const Scene* findScene() const;

        AudioPlayback _audioPlayback {};
        std::vector<std::string> _paths {}; //UTF-8, in the order they were opened
        std::string _openPath {}; //UTF-8, empty while nothing is open
        uSize _current { 0 }; //the remembered file playing, or last played
        Playing _playing { Playing::Nothing };
        bool _isShownPlaying { false };
        Signal<>
            _onFileOpened,
            _onFileOpenedAsync;
    };
}