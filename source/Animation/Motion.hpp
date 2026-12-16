#pragma once
#include "IncludeHelper.hpp"
#include "Transition.hpp"
#include <chrono>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief What a motion moves. The rotation in degrees, the size as a factor of the widget's, or the position
    RFG_EXPORT enum class MotionKind : u32
    {
        Rotate,
        Scale,
        Move
    };

    /// @brief The axis a motion moves along.
    RFG_EXPORT enum class MotionAxis : u32
    {
        X,
        Y,
        Z
    };

    /// @brief One motion's runs between two values: IWidget::RotateZ({ ._From = 0.0f, ._To = 360.0f, ._Speed = 20.0f }) turns a
    ///        widget for ever. A rotation turns around the widget's own axis, From and To counted from the rotation it was
    ///        given. A Move's values are absolute, except for a widget a Lasagna or another container places, where they count
    ///        from that place. A Scale's are a factor of the widget's size
    RFG_EXPORT struct MotionRun
    {
        f32
            _From { 0.0f },
            _To { 0.0f },
            _Speed { 0.0f }; //units per second; a run lasts |To - From| / Speed. 0 holds the value at From.
        /// @bechaml name Repeat
        uSize _RepeatCount { 0 }; //runs; 0 runs for ever
        Easing _Easing { Easing::Linear }; //the curve of every run
        bool _Alternate { false }; //every other run goes back from To to From; otherwise each starts over at From
    };

    /// @brief Keeps a widget on another of its Environment, turned like it: IWidget::Follow({ ._Widget = "HoverModel",
    ///        ._Offset = glm::vec3(0.0f, 0.0f, 0.01f) }). The offset is in the followed widget's own frame, in the Environment's
    ///        units. An empty name follows nothing
    RFG_EXPORT struct WidgetFollow
    {
        std::string _Widget {};
        glm::vec3 _Offset { 0.0f };
    };

    /// @brief What a widget looks at
    RFG_EXPORT enum class LookAtKind : u32
    {
        Widget,
        Camera
    };

    /// @brief The axes along which a widget looks at its target as if it lay mirrored (as a mask)
    RFG_EXPORT enum class LookAtInversionMask : u32
    {
        None = 0,
        X = 1,
        Y = 1 << 1,
        Z = 1 << 2
    };

    RFG_EXPORT constexpr LookAtInversionMask operator |(const LookAtInversionMask left, const LookAtInversionMask right)
    {
        return static_cast<LookAtInversionMask>(static_cast<u32>(left) | static_cast<u32>(right));
    }

    RFG_EXPORT constexpr bool HasLookAtInversion(const LookAtInversionMask mask, const LookAtInversionMask axis)
    {
        return 0 != (static_cast<u32>(mask) & static_cast<u32>(axis));
    }

    /// @brief What a widget keeps turned toward: IWidget::LookAt({ ._Kind = LookAtKind::Camera, ._Widget = "" }, LookAtInversionMask::X | LookAtInversionMask::Y).
    ///        A Widget with an empty name looks at nothing
    RFG_EXPORT struct LookAtTarget
    {
        LookAtKind _Kind { LookAtKind::Widget };
        std::string _Widget {};
    };

    /// @brief One motion as a widget or a flavor keeps it: what it moves along which axis, its runs, and the state it runs in.
    ///        Without a state it runs all the time
    RFG_EXPORT struct Motion
    {
        MotionKind _Kind { MotionKind::Rotate };
        MotionAxis _Axis { MotionAxis::X };
        MotionRun _Run {};
        std::optional<ColorState> _State {};
    };

    /// @brief A widget's motions, worked out from the clock like transitions, so they run the same at any frame rate. Motions
    ///        without a state run from the first one added; one with a state starts when the widget enters it, and once the
    ///        widget leaves it finishes its run (with Alternate the way back too), as a Flash does. A Hover motion goes on
    ///        while the widget is clicked. All of them pause and resume as a whole
    RFG_EXPORT class Motions final
    {
    public:
        /// @brief Adds a motion; it replaces one of the same kind, axis and state.
        void Add(const MotionKind kind, const MotionAxis axis, const MotionRun& run);
        void Add(const MotionKind kind, const MotionAxis axis, const MotionRun& run, const ColorState state);

        /// @brief Takes the motions the widget's flavors give it, in their order, in place of the ones they gave before. One
        ///        of the same kind, axis and state as one of the widget's own is left out, as the widget's own wins
        void SetFlavorMotions(std::span<const Motion> motions);

        /// @brief Removes every motion, so the widget shows its placement as it is again
        void Clear();

        /// @brief Starts the motions of the state the widget entered, and lets the others finish their run
        void FollowState(const ColorState state);

        /// @brief Holds every motion where it is, and goes on from there on Resume
        void Pause();
        void Resume();

        bool IsPaused() const;
        bool IsEmpty() const;

        /// @brief Whether any motion moves that kind
        bool Has(const MotionKind kind) const;

        /// @brief The base with the running motions of the kind applied to it now: their axes set to their value (a Scale's
        ///        times the base, a Move's added to it when isMoveAnOffset), the other axes kept. Not for rotations
        glm::vec3 Apply(const MotionKind kind, const glm::vec3& base, const bool isMoveAnOffset) const;

        /// @brief The base rotation in degrees with the running rotations turned on top of it, in their order (the widget's own
        ///        first, then its flavors'), each around the widget's own axis as the ones before it left it. A RotateX after a
        ///        RotateY tilts around the turned X axis
        glm::vec3 ApplyRotation(const glm::vec3& baseDegrees) const;

    private:
        struct Entry
        {
            Motion _Motion {};
            f32 _StartSeconds { 0.0f }; //on the motions' clock, when its state was entered
            std::optional<f32> _EndSeconds {}; //on the motions' clock, when it finishes after its state was left
            bool
                _IsInState { false },
                _IsFromFlavor { false };
        };

        /// @brief Adds the entry in place of one of the same kind, axis and state, after the widget's own and before the
        ///        flavors' motions
        void add(const Entry& entry);

        /// @brief Starts the clock when the first motion comes in
        void startClock();

        /// @brief Has the entry follow the widget's state. Starts it on entering, lets it finish its run on leaving. A Clicked
        ///        motion starts over on every click
        void followState(Entry& entry, const f32 seconds) const;

        /// @brief The seconds the motions have run, without the time they were paused
        f32 getSeconds() const;

        /// @brief The entry's value now, or nothing while it doesn't run. Before its state, or once it finished after it
        static std::optional<f32> getEntryValue(const Entry& entry, const f32 seconds);

        /// @brief When a motion that left its state after the given seconds of its own ends, in its own seconds. At the end of
        ///        its current run, with Alternate of its way back, and at the latest after its last run
        static f32 getFinishSeconds(const MotionRun& run, const f32 seconds);

        /// @brief Whether a motion of the state runs while the widget is in the given one. Hover's go on while it's clicked
        static bool isRunningIn(const ColorState motionState, const ColorState state);

        /// @brief Whether two motions move the same kind along the same axis in the same state, so one replaces the other
        static bool isSameMotion(const Motion& first, const Motion& second);

        /// @brief A motion's value after the seconds
        static f32 getValue(const MotionRun& run, const f32 seconds);

        std::vector<Entry> _entries {};
        std::chrono::steady_clock::time_point
            _start {},
            _pausedAt {};
        std::chrono::steady_clock::duration _pausedFor { 0 };
        ColorState _state { ColorState::Enabled }; //the widget's, which a motion added later starts in
        bool _isPaused { false };
    };
}