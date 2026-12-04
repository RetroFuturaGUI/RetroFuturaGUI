#pragma once
#include "AudioPlayback.hpp"
#include "IWidget.hpp"
#include "Plane.hpp"
#include "VideoPlayback.hpp"
#include <memory>
#include <span>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    class Video final : public IWidget
    {
    public:
        Video(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        ~Video();
        Video(const Video&) = delete;
        Video(Video&&) = delete;
        auto operator =(const Video&) = delete;
        auto operator =(Video&&) = delete;

        /// @brief Draws the Video
        void Draw() override;
        bool OpenVideoFile(std::string_view file);

        /// @brief Closes the file, so nothing holds it open, until OpenVideoFile opens one again.
        void Close();
        bool IsOpen() const;

        /// @brief Returns whether the open file is playing. false while paused, stopped, at its end or with none open
        bool IsPlaying() const;

        void Play();
        void Pause();
        void Stop();
        bool Seek(const i64 milliseconds);

        /// @brief The open file's length in milliseconds, 0 while none is open.
        i64 GetDuration() const;

        /// @brief The video sound's level per channel, linear RMS 0.0 to ~1.0 - see AudioPlayback::GetChannelVolume.
        f32 GetChannelVolume(const u32 channel) const;

        /// @brief The video sound's spectrum, one level per frequency band, 0 to 1 - see AudioPlayback::GetFrequencyBands.
        /// The Update loop keeps the levels current in place, so bind a Histogram to it once.
        std::span<const f32> GetFrequencyBands() const;

        /// @brief Sets how many bands GetFrequencyBands reports - see AudioPlayback::SetFrequencyBandCount.
        void SetFrequencyBandCount(const uSize bandCount);

        /// @brief Returns how many bands GetFrequencyBands reports, 0 without a sound
        uSize GetFrequencyBandCount() const;

    protected:
        void applySize(const glm::vec3& size) override;

        void applyPosition(const glm::vec3& position) override;

    private:
        /// @brief Moves the picture on to the one due now, also while the Video is hidden or its window sits in a background tab.
        void update() override;

        void fitGeometryToTexture();

        std::unique_ptr<AudioPlayback> _audioPlayback {};
        std::unique_ptr<VideoPlayback> _videoPlayback {};
        std::unique_ptr<Plane> _plane { nullptr }; //shows the video's texture as its image
        std::vector<glm::vec4> _planeColors { glm::vec4(0.0f) }; //transparent, so the picture shows as it is. The plane keeps a span over it
        f32 _textureAspectRatio { 1.777f };
    };
}