#include "Motion.hpp"
#include "Math.hpp"
#include <algorithm>
#include <cmath>

void RetroFuturaGUI::Motions::Add(const MotionKind kind, const MotionAxis axis, const MotionRun& run)
{
    add(Entry { ._Motion = Motion { ._Kind = kind, ._Axis = axis, ._Run = run, ._State = std::nullopt } });
}

void RetroFuturaGUI::Motions::Add(const MotionKind kind, const MotionAxis axis, const MotionRun& run, const ColorState state)
{
    add(Entry { ._Motion = Motion { ._Kind = kind, ._Axis = axis, ._Run = run, ._State = state } });
}

void RetroFuturaGUI::Motions::SetFlavorMotions(std::span<const Motion> motions)
{
    std::erase_if(_entries, [](const Entry& entry) { return entry._IsFromFlavor; });

    if(motions.empty())
        return;

    startClock();
    const f32 seconds { getSeconds() };

    for(const Motion& motion : motions)
    {
        //The widget's own motion wins, and so does the first flavor's.
        if(std::ranges::any_of(_entries, [&motion](const Entry& entry) { return isSameMotion(entry._Motion, motion); }))
            continue;

        Entry& entry { _entries.emplace_back(Entry { ._Motion = motion, ._IsFromFlavor = true }) };
        followState(entry, seconds);
    }
}

void RetroFuturaGUI::Motions::Clear()
{
    _entries.clear();
    _isPaused = false;
}

void RetroFuturaGUI::Motions::FollowState(const ColorState state)
{
    if(state == _state)
        return;

    _state = state;
    const f32 seconds { getSeconds() };

    for(Entry& entry : _entries)
        followState(entry, seconds);
}

void RetroFuturaGUI::Motions::Pause()
{
    if(_isPaused)
        return;

    _isPaused = true;
    _pausedAt = std::chrono::steady_clock::now();
}

void RetroFuturaGUI::Motions::Resume()
{
    if(!_isPaused)
        return;

    _isPaused = false;
    _pausedFor += std::chrono::steady_clock::now() - _pausedAt;
}

bool RetroFuturaGUI::Motions::IsPaused() const
{
    return _isPaused;
}

bool RetroFuturaGUI::Motions::IsEmpty() const
{
    return _entries.empty();
}

bool RetroFuturaGUI::Motions::Has(const MotionKind kind) const
{
    return std::ranges::any_of(_entries, [kind](const Entry& entry) { return kind == entry._Motion._Kind; });
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Motions::Apply(const MotionKind kind, const Vector3& base, const bool isMoveAnOffset) const
{
    Vector3 shown { base };
    const f32 seconds { getSeconds() };

    for(const Entry& entry : _entries)
    {
        if(kind != entry._Motion._Kind)
            continue;

        const std::optional<f32> value { getEntryValue(entry, seconds) };

        if(!value)
            continue;

        const uSize axis { static_cast<uSize>(entry._Motion._Axis) };

        if(MotionKind::Scale == kind)
            shown[axis] = base[axis] * *value;
        else if(MotionKind::Move == kind && isMoveAnOffset)
            shown[axis] = base[axis] + *value;
        else
            shown[axis] = *value;
    }

    return shown;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Motions::ApplyRotation(const Vector3& baseDegrees) const
{
    Matrix4 rotation { Matrix4::Rotation(baseDegrees) };
    const f32 seconds { getSeconds() };
    bool isTurned { false };

    for(const Entry& entry : _entries)
    {
        if(MotionKind::Rotate != entry._Motion._Kind)
            continue;

        const std::optional<f32> degrees { getEntryValue(entry, seconds) };

        if(!degrees)
            continue;

        Vector3 turn { 0.0f };
        turn[static_cast<uSize>(entry._Motion._Axis)] = *degrees;
        rotation = rotation * Matrix4::Rotation(turn); //on the right, so around the axis as turned so far.
        isTurned = true;
    }

    if(!isTurned)
        return baseDegrees; //as given, rather than back from the matrix.

    return rotation.GetRotation();
}

void RetroFuturaGUI::Motions::add(const Entry& entry)
{
    std::erase_if(_entries, [&entry](const Entry& existing) { return isSameMotion(existing._Motion, entry._Motion); });
    startClock();

    //Before the flavors' motions, so the widget's own turn it first and theirs around the axes as the widget's left them.
    const auto firstFromFlavor { std::ranges::find_if(_entries, [](const Entry& existing) { return existing._IsFromFlavor; }) };
    followState(*_entries.insert(firstFromFlavor, entry), getSeconds());
}

void RetroFuturaGUI::Motions::startClock()
{
    if(!_entries.empty())
        return;

    _start = std::chrono::steady_clock::now();
    _pausedAt = _start;
    _pausedFor = std::chrono::steady_clock::duration { 0 };
}

void RetroFuturaGUI::Motions::followState(Entry& entry, const f32 seconds) const
{
    if(!entry._Motion._State)
        return;

    const ColorState motionState { *entry._Motion._State };
    const bool isInState { isRunningIn(motionState, _state) };

    if(isInState == entry._IsInState)
        return;

    entry._IsInState = isInState;

    if(!isInState)
    {
        entry._EndSeconds = entry._StartSeconds + getFinishSeconds(entry._Motion._Run, seconds - entry._StartSeconds);
        return;
    }

    //One still finishing goes on where it is, so it doesn't jump; a click starts over every time.
    const bool isFinishing { entry._EndSeconds && seconds < *entry._EndSeconds };
    entry._EndSeconds.reset();

    if(isFinishing && ColorState::Clicked != motionState)
        return;

    entry._StartSeconds = seconds;
}

f32 RetroFuturaGUI::Motions::getSeconds() const
{
    const std::chrono::steady_clock::time_point now { _isPaused ? _pausedAt : std::chrono::steady_clock::now() };
    return std::chrono::duration<f32>(now - _start - _pausedFor).count();
}

std::optional<f32> RetroFuturaGUI::Motions::getEntryValue(const Entry& entry, const f32 seconds)
{
    if(!entry._Motion._State)
        return getValue(entry._Motion._Run, seconds);

    if(!entry._IsInState && (!entry._EndSeconds || *entry._EndSeconds <= seconds))
        return std::nullopt; //not in its state, or finished since.

    return getValue(entry._Motion._Run, seconds - entry._StartSeconds);
}

f32 RetroFuturaGUI::Motions::getFinishSeconds(const MotionRun& run, const f32 seconds)
{
    const f32 distance { std::abs(run._To - run._From) };

    if(0.0f >= run._Speed || 0.0f >= distance)
        return seconds;

    const f32 runSeconds { distance / run._Speed };
    f32 runs { std::floor(seconds / runSeconds) + 1.0f };

    if(run._Alternate && 1.0f == std::fmod(runs, 2.0f))
        runs += 1.0f; //back to From.

    if(0 < run._RepeatCount)
        runs = std::min(runs, static_cast<f32>(run._RepeatCount));

    return std::max(seconds, runs * runSeconds);
}

bool RetroFuturaGUI::Motions::isRunningIn(const ColorState motionState, const ColorState state)
{
    return motionState == state || (ColorState::Hover == motionState && ColorState::Clicked == state);
}

bool RetroFuturaGUI::Motions::isSameMotion(const Motion& first, const Motion& second)
{
    return first._Kind == second._Kind && first._Axis == second._Axis && first._State == second._State;
}

f32 RetroFuturaGUI::Motions::getValue(const MotionRun& run, const f32 seconds)
{
    const f32 distance { std::abs(run._To - run._From) };

    if(0.0f >= run._Speed || 0.0f >= distance)
        return run._From;

    const f32 runSeconds { distance / run._Speed };
    const f32 runs { seconds / runSeconds };

    //Once the last run is over the motion rests where it ended: at From after an even number of alternating runs, else at To.
    if(0 < run._RepeatCount && static_cast<f32>(run._RepeatCount) <= runs)
        return run._Alternate && 0 == run._RepeatCount % 2 ? run._From : run._To;

    const f32 runIndex { std::floor(runs) };
    const f32 progress { Transitions::Ease(runs - runIndex, run._Easing) };
    const bool isGoingBack { run._Alternate && 1.0f == std::fmod(runIndex, 2.0f) };
    return isGoingBack ? std::lerp(run._To, run._From, progress) : std::lerp(run._From, run._To, progress);
}
