#pragma once
#include "IncludeHelper.hpp"
#include "Transition.hpp"
#include <chrono>
#include <optional>
#include <span>
#include <vector>

namespace RetroFuturaGUI
{
    class Glow;
    class InnerGlow;

    /// @brief The first and the last step of a flash's loop
    RFG_EXPORT struct FlashLoop
    {
        uSize
            _FirstStep { 0 },
            _LastStep { 0 };
    };

    /// @brief A glow's flash. While its widget is in the color state set by SetOn, the glow's opacity and how far its radius
    ///        grows run through a list of steps, rising quickly and falling back. The steps before the loop flash the glow up,
    ///        the loop repeats, and the steps after it end the flash, whose last step goes back to the glow's own values.
    ///        Without a loop the last step is the ending. Each section's time is shared evenly by its steps. When the state
    ///        ends, the flash finishes the loop's current iteration, or one whole iteration if the loop hadn't started, then
    ///        the ending. Entering the state again restarts it. While it runs, it replaces the glow of the state shown, and a
    ///        glow that isn't shown shows for as long as it runs. Off until it has opacities. Reached by GetFlash():
    ///        button.GetBorder().GetGlow().GetFlash().SetOpacities(opacities)
    class Flash
    {
    public:
        Flash() = default;
        Flash(const Flash&) = delete;
        Flash(Flash&&) = delete;
        auto operator =(const Flash&) = delete;
        auto operator =(Flash&&) = delete;
        ~Flash() = default;

        /// @brief Sets the color state that starts the flash. Clicked by default
        void SetOn(const ColorState state);
        ColorState GetOn() const;

        /// @brief Sets the glow's opacity per step, 0 to 1. It takes the place of the alpha of the glow's colors, which stay.
        ///        No opacities, the default, turn the flash off
        void SetOpacities(std::span<const f32> opacities);
        const std::vector<f32>& GetOpacities() const;

        /// @brief Sets how far the radius grows past the glow's width per step, in pixels. A step without one doesn't grow it.
        ///        Only the glows of a background and a border grow: a text renders its glow's glyphs once per width
        void SetWidths(std::span<const f32> widths);
        const std::vector<f32>& GetWidths() const;

        /// @brief Sets the curve every step moves along. EaseOut by default
        void SetEasing(const Easing easing);
        Easing GetEasing() const;

        /// @brief Sets the first and the last step of the loop. A loop that doesn't fit into the steps plays as none
        void SetLoop(const uSize firstStep, const uSize lastStep);

        /// @brief Plays the steps once, straight through, the last one as the ending. No loop is the default
        void ClearLoop();
        const std::optional<FlashLoop>& GetLoop() const;

        /// @brief Sets how many times the loop runs. 0, the default, runs it for as long as the state lasts
        void SetRepeat(const uSize repeatCount);
        uSize GetRepeat() const;

        /// @brief Set how long the flash-up, one iteration of the loop and the ending take, all of their steps together. A
        ///        section without steps ignores its time
        void SetStartTime(const std::chrono::milliseconds time);
        void SetLoopTime(const std::chrono::milliseconds time);
        void SetEndTime(const std::chrono::milliseconds time);
        std::chrono::milliseconds GetStartTime() const;
        std::chrono::milliseconds GetLoopTime() const;
        std::chrono::milliseconds GetEndTime() const;

    private:
        friend class Glow; //hold it
        friend class InnerGlow;

        /// @brief What the flash shows at a moment: its opacity, how much of the glow's own alpha it takes the place of, and
        ///        how far it grows the radius. A weight of 0 shows the glow as it is
        struct Look
        {
            f32
                _Opacity { 0.0f },
                _Weight { 0.0f },
                _Width { 0.0f };
        };

        /// @brief Some steps in a row, each taking the same share of the section's time
        struct Section
        {
            uSize
                _FirstStep { 0 },
                _StepCount { 0 };
            f32 _StepSeconds { 0.0f };
        };

        /// @brief The flash-up, the loop and the ending
        struct Sections
        {
            Section
                _Start {},
                _Loop {},
                _End {};
        };

        /// @brief Takes the settings from a flavor's flash while none of this one's setters was called. nullptr keeps its own.
        ///        Called by the glow whenever its flavors change
        void followStyle(const Flash* styled);

        /// @brief The flash whose settings show. This one once one of its setters was called, else the flavor's it follows
        const Flash& shown() const;

        /// @brief Starts the flash when the glow enters its state, and lets it finish when the glow leaves it. Called by the
        ///        glow on every change of its state
        void followState(const ColorState state);

        /// @brief Whether the flash shows something now
        bool isRunning() const;

        /// @brief Whether the flash has steps, so it can show something once its state comes
        bool hasSteps() const;

        /// @brief How far the flash grows the radius now, in pixels
        f32 getWidth() const;

        /// @brief The colors with the flash's opacity in place of their alpha, as much as it shows now. A glow that isn't
        ///        shown counts as transparent where the flash blends from or back to it
        std::span<const glm::vec4> applyTo(std::span<const glm::vec4> colors, const bool isGlowShown);

        /// @brief What the flash shows at the moment, nothing once it's over or before it started
        std::optional<Look> getLook(const std::chrono::steady_clock::time_point now) const;

        /// @brief Splits the steps into their sections, with the time each step takes
        Sections getSections() const;

        /// @brief Some steps in a row, sharing the time evenly
        static Section getSection(const uSize firstStep, const uSize stepCount, const std::chrono::milliseconds time);

        /// @brief How many times the loop plays, nothing while it runs for as long as the state lasts
        std::optional<uSize> getLoopRunCount(const Sections& sections) const;

        /// @brief The look of a step
        Look getStepLook(const uSize step) const;

        /// @brief The look on the way from one to the other, by eased progress from 0 to 1
        static Look blend(const Look& from, const Look& to, const f32 progress);

        const Flash* _styled { nullptr }; //a flavor's flash, whose settings show until one is set here.
        bool _hasOwnSettings { false };
        ColorState _on { ColorState::Clicked };
        std::vector<f32>
            _opacities {},
            _widths {};
        Easing _easing { Easing::EaseOut };
        std::optional<FlashLoop> _loop {};
        uSize _repeatCount { 0 };
        std::chrono::milliseconds
            _startTime { 100 },
            _loopTime { 300 },
            _endTime { 500 };

        std::chrono::steady_clock::time_point
            _start {},
            _stateEnd {};
        Look _from {}; //what the glow showed as the flash started. Its own look, or what a restarted flash showed
        bool
            _isStarted { false },
            _isInState { false };
        std::vector<glm::vec4> _flashedColors {}; //the colors handed back by applyTo
    };
}