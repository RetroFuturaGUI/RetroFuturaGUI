#include "MediaPlayerCode.hpp"
#include "FileExplorer.hpp"
#include "Scene.hpp"
#include "Window.hpp"
#include <algorithm>
#include <filesystem>
#include <format>

namespace
{
    constexpr std::string_view PlayIconPath { "Resources/Images/MediaPlay.svg" };
    constexpr std::string_view PauseIconPath { "Resources/Images/MediaPause.svg" };
    constexpr std::string_view VideoExtensions { ".mp4, .m4v, .mkv, .webm, .mov, .avi, .wmv, .mpg, .mpeg, .ts, .ogv" };
    constexpr std::string_view AudioExtensions { ".mp3, .flac, .wav, .aif, .aiff, .ogg, .opus, .m4a, .aac, .wma, .hca, .mod, .xm, .s3m, .it" };

    std::filesystem::path toPath(const std::string& utf8)
    {
        return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
    }

    std::string toUtf8(const std::filesystem::path& path)
    {
        const std::u8string utf8 { path.u8string() };
        return std::string(utf8.begin(), utf8.end());
    }
}

const std::string& RetroFuturaGUI::Prefabs::MediaPlayerCode::GetOpenPath() const
{
    return _openPath;
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::Connect_OnFileOpened(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onFileOpenedAsync.Connect(slot);
    else
        _onFileOpened.Connect(slot);
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::Disconnect_OnFileOpened(const typename Signal<>::Slot& slot)
{
    _onFileOpened.Disconnect(slot);
    _onFileOpenedAsync.Disconnect(slot);
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::Initialize()
{
    showScreen();
    showPlaying(false);
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::FollowPlayback()
{
    showScreen();
    const bool playing { isPlaying() };

    if(playing == _isShownPlaying)
        return;

    showPlaying(playing);
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::OpenFiles()
{
    Prefab* prefab { _widgets._Prefab.Get() };

    if(!prefab)
        return;

    Window* window { Window::FromSurface(prefab->GetParentWindow()) };

    if(!window)
        return;

    using Flags = FileExplorer::FileExplorerFlags;
    const FileExplorerRequest request {
        ._Title = "Open media files",
        ._StartPath = getStartPath(),
        ._Flags = Flags::MultiFile | Flags::MediaPreview,
        ._Filters = {
            { ._Name = "Video and audio", ._Extensions = std::format("{}, {}", VideoExtensions, AudioExtensions) },
            { ._Name = "Video", ._Extensions = std::string(VideoExtensions) },
            { ._Name = "Audio", ._Extensions = std::string(AudioExtensions) },
            { ._Name = "All files", ._Extensions = ".*" } } };

    const Scene* scene { findScene() };
    FileExplorer* explorer { scene ? window->OpenPopup(*scene, PopupTypes::File, request) : window->OpenPopup(PopupTypes::File, request) };

    if(!explorer)
        return;

    //Reached through the prefab, which may be gone by the time a file is picked, and its code with it
    explorer->Connect_OnResult([prefabReference = _widgets._Prefab](std::vector<std::string> paths)
        {
            if(!prefabReference)
                return;

            MediaPlayerCode* code { prefabReference->GetCode<MediaPlayerCode>() };

            if(!code)
                return;

            code->takePaths(paths);
        }, false);
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::PlayOrPause()
{
    Video* screen { _widgets._Screen.Get() };

    if(!screen)
        return;

    switch(_playing)
    {
        case Playing::Video:
            if(screen->IsPlaying())
                screen->Pause();
            else
                screen->Play();
            break;
        case Playing::Audio:
            if(_audioPlayback.IsPlaying())
                _audioPlayback.PausePlaying();
            else
                _audioPlayback.StartPlaying();
            break;
        case Playing::Nothing:
        default://Nothing open yet
            if(!playAt(_current))
                OpenFiles();
            break;
    }

    showPlaying(isPlaying());
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::Stop()
{
    Video* screen { _widgets._Screen.Get() };

    if(!screen)
        return;

    if(Playing::Video == _playing)
        screen->Stop();
    else if(Playing::Audio == _playing)
        _audioPlayback.StopPlaying();

    showPlaying(false);
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::Next()
{
    stepBy(1);
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::Previous()
{
    stepBy(-1);
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::takePaths(const std::vector<std::string>& paths)
{
    if(paths.empty())
        return;

    for(const std::string& path : paths)
    {
        if(std::ranges::find(_paths, path) == _paths.end())
            _paths.push_back(path);
    }

    const auto first { std::ranges::find(_paths, paths.front()) };
    playAt(static_cast<uSize>(first - _paths.begin()));
}

bool RetroFuturaGUI::Prefabs::MediaPlayerCode::playAt(const uSize index)
{
    Video* screen { _widgets._Screen.Get() };

    if(!screen)
        return false;

    if(_paths.size() <= index)
        return false;

    const std::string& path { _paths[index] };
    _current = index;
    _audioPlayback.StopPlaying();
    screen->Stop();

    //A file with a picture plays as a video. One without (audio file) through the AudioPlayback. Opening a file closes
    //the one the Video had, so it doesn't show its last picture
    if(screen->OpenVideoFile(path))
    {
        _playing = Playing::Video;
        screen->Play();
    }
    else if(_audioPlayback.InitDevice() && _audioPlayback.OpenAudioFile(path))
    {
        _playing = Playing::Audio;
        _audioPlayback.StartPlaying();
        bindSpectrum();
    }
    else
    {
        _playing = Playing::Nothing;
        _openPath.clear();
        showScreen();
        showPlaying(false);
        showTitle(std::format("Can't play {}", toUtf8(toPath(path).filename())));
        return false;
    }

    _openPath = path;
    showScreen();
    showPlaying(isPlaying());
    showTitle({});
    _onFileOpened.Emit();
    _onFileOpenedAsync.EmitAsync();
    return true;
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::stepBy(const i32 places)
{
    if(_paths.empty())
        return;

    const i32 count { static_cast<i32>(_paths.size()) };
    const i32 index { ((static_cast<i32>(_current) + places) % count + count) % count };
    playAt(static_cast<uSize>(index));
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::bindSpectrum()
{
    Histogram* spectrum { _widgets._Spectrum.Get() };

    if(!spectrum)
        return;

    spectrum->SetData(_audioPlayback.GetFrequencyBands(), false);
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::showScreen()
{
    Lasagna* root { _widgets._Root.Get() };

    if(!root)
        return;

    Video* screen { _widgets._Screen.Get() };

    if(!screen)
        return;

    Histogram* spectrum { _widgets._Spectrum.Get() };

    if(!spectrum)
        return;

    //The spectrum also stands in for the screen while nothing plays, so the player doesn't show an empty hole
    const bool showVideo { Playing::Video == _playing };
    const bool showSpectrum { !showVideo && spectrum->IsEnabled() };

    if(showVideo != root->IsWidgetShown(screen->GetName()))
        root->ShowWidget(screen->GetName(), showVideo);

    if(showSpectrum != root->IsWidgetShown(spectrum->GetName()))
        root->ShowWidget(spectrum->GetName(), showSpectrum);
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::showPlaying(const bool isPlaying)
{
    _isShownPlaying = isPlaying;
    Button* playPause { _widgets._PlayPauseButton.Get() };

    if(!playPause)
        return;

    playPause->SetIconPath(isPlaying ? PauseIconPath : PlayIconPath);
    playPause->SetTooltipText(isPlaying ? "Pause" : "Play");
}

void RetroFuturaGUI::Prefabs::MediaPlayerCode::showTitle(const std::string& text)
{
    Label* title { _widgets._Title.Get() };

    if(!title)
        return;

    if(!text.empty())
    {
        title->GetText().SetString(text, false);
        return;
    }

    if(_paths.size() <= _current)
        return;

    title->GetText().SetString(std::format("{} ({}/{})", toUtf8(toPath(_paths[_current]).filename()), _current + 1, _paths.size()), false);
}

bool RetroFuturaGUI::Prefabs::MediaPlayerCode::isPlaying() const
{
    if(Playing::Audio == _playing)
        return _audioPlayback.IsPlaying();

    if(Playing::Video != _playing)
        return false;

    const Video* screen { _widgets._Screen.Get() };

    if(!screen)
        return false;

    return screen->IsPlaying();
}

std::string RetroFuturaGUI::Prefabs::MediaPlayerCode::getStartPath() const
{
    if(_paths.size() <= _current)
        return {};

    return toUtf8(toPath(_paths[_current]).parent_path());
}

const RetroFuturaGUI::Scene* RetroFuturaGUI::Prefabs::MediaPlayerCode::findScene() const
{
    const Prefab* prefab { _widgets._Prefab.Get() };

    if(!prefab)
        return nullptr;

    for(const IHierarchyNode* node { prefab->GetParent() }; node; node = node->GetParent())
    {
        const Scene* scene { dynamic_cast<const Scene*>(node) };

        if(scene)
            return scene;
    }

    return nullptr;
}