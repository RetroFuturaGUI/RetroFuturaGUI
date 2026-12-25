#include "Flash.hpp"
#include <algorithm>
#include <cmath>

void RetroFuturaGUI::Flash::SetOn(const ColorState state)
{
    _hasOwnSettings = true;
    _on = state;
}

RetroFuturaGUI::ColorState RetroFuturaGUI::Flash::GetOn() const
{
    return _on;
}

void RetroFuturaGUI::Flash::SetOpacities(std::span<const f32> opacities)
{
    _hasOwnSettings = true;
    _opacities.assign(opacities.begin(), opacities.end());

    for(f32& opacity : _opacities)
        opacity = std::clamp(opacity, 0.0f, 1.0f);
}

const std::vector<f32>& RetroFuturaGUI::Flash::GetOpacities() const
{
    return _opacities;
}

void RetroFuturaGUI::Flash::SetWidths(std::span<const f32> widths)
{
    _hasOwnSettings = true;
    _widths.assign(widths.begin(), widths.end());
}

const std::vector<f32>& RetroFuturaGUI::Flash::GetWidths() const
{
    return _widths;
}

void RetroFuturaGUI::Flash::SetEasing(const Easing easing)
{
    _hasOwnSettings = true;
    _easing = easing;
}

RetroFuturaGUI::Easing RetroFuturaGUI::Flash::GetEasing() const
{
    return _easing;
}

void RetroFuturaGUI::Flash::SetLoop(const uSize firstStep, const uSize lastStep)
{
    _hasOwnSettings = true;
    _loop = FlashLoop { ._FirstStep = firstStep, ._LastStep = lastStep };
}

void RetroFuturaGUI::Flash::ClearLoop()
{
    _hasOwnSettings = true;
    _loop.reset();
}

const std::optional<RetroFuturaGUI::FlashLoop>& RetroFuturaGUI::Flash::GetLoop() const
{
    return _loop;
}

void RetroFuturaGUI::Flash::SetRepeat(const uSize repeatCount)
{
    _hasOwnSettings = true;
    _repeatCount = repeatCount;
}

uSize RetroFuturaGUI::Flash::GetRepeat() const
{
    return _repeatCount;
}

void RetroFuturaGUI::Flash::SetStartTime(const std::chrono::milliseconds time)
{
    _hasOwnSettings = true;
    _startTime = std::max(time, std::chrono::milliseconds(0));
}

void RetroFuturaGUI::Flash::SetLoopTime(const std::chrono::milliseconds time)
{
    _hasOwnSettings = true;
    _loopTime = std::max(time, std::chrono::milliseconds(0));
}

void RetroFuturaGUI::Flash::SetEndTime(const std::chrono::milliseconds time)
{
    _hasOwnSettings = true;
    _endTime = std::max(time, std::chrono::milliseconds(0));
}

std::chrono::milliseconds RetroFuturaGUI::Flash::GetStartTime() const
{
    return _startTime;
}

std::chrono::milliseconds RetroFuturaGUI::Flash::GetLoopTime() const
{
    return _loopTime;
}

std::chrono::milliseconds RetroFuturaGUI::Flash::GetEndTime() const
{
    return _endTime;
}

void RetroFuturaGUI::Flash::followStyle(const Flash* styled)
{
    _styled = styled;
}

const RetroFuturaGUI::Flash& RetroFuturaGUI::Flash::shown() const
{
    if(_hasOwnSettings || !_styled)
        return *this;

    return *_styled;
}

void RetroFuturaGUI::Flash::followState(const ColorState state)
{
    const Flash& settings { shown() }; //a flavor's flash until one of this one's setters was called
    const bool isInState { settings._on == state };

    if(isInState == _isInState)
        return;

    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };

    if(!isInState)
    {
        _isInState = false;
        _stateEnd = now;
        return;
    }

    //A flash still running restarts from what it shows, so it doesn't jump.
    _from = getLook(now).value_or(Look {});
    _isInState = true;
    _isStarted = true;
    _start = now;
}

bool RetroFuturaGUI::Flash::isRunning() const
{
    return getLook(std::chrono::steady_clock::now()).has_value();
}

bool RetroFuturaGUI::Flash::hasSteps() const
{
    const Flash& settings { shown() }; //a flavor's flash until one of this one's setters was called
    return !settings._opacities.empty();
}

f32 RetroFuturaGUI::Flash::getWidth() const
{
    return getLook(std::chrono::steady_clock::now()).value_or(Look {})._Width;
}

std::span<const RetroFuturaGUI::Vector4> RetroFuturaGUI::Flash::applyTo(std::span<const Vector4> colors, const bool isGlowShown)
{
    const std::optional<Look> look { getLook(std::chrono::steady_clock::now()) };

    if(!look)
        return colors;

    _flashedColors.assign(colors.begin(), colors.end());

    for(Vector4& color : _flashedColors)
        color._A = std::lerp(isGlowShown ? color._A : 0.0f, look->_Opacity, look->_Weight);

    return _flashedColors;
}

std::optional<RetroFuturaGUI::Flash::Look> RetroFuturaGUI::Flash::getLook(const std::chrono::steady_clock::time_point now) const
{
    const Flash& settings { shown() }; //a flavor's flash until one of this one's setters was called.
    if(!_isStarted)
        return std::nullopt;

    if(settings._opacities.empty())
        return std::nullopt;

    const Sections sections { getSections() };
    f32 seconds { std::chrono::duration<f32>(now - _start).count() };

    //The look the section before ended on, which the next one starts from.
    Look reached { _from };

    const Section& start { sections._Start };
    const f32 startSeconds { start._StepSeconds * static_cast<f32>(start._StepCount) };

    if(startSeconds > seconds)
    {
        const uSize step { std::min(static_cast<uSize>(seconds / start._StepSeconds), start._StepCount - 1) };
        const f32 progress { (seconds - static_cast<f32>(step) * start._StepSeconds) / start._StepSeconds };
        const Look from { 0 == step ? _from : getStepLook(start._FirstStep + step - 1) };
        return blend(from, getStepLook(start._FirstStep + step), Transitions::Ease(progress, settings._easing));
    }

    seconds -= startSeconds;

    if(0 < start._StepCount)
        reached = getStepLook(start._FirstStep + start._StepCount - 1);

    const Section& loop { sections._Loop };
    const f32 runSeconds { loop._StepSeconds * static_cast<f32>(loop._StepCount) };
    const std::optional<uSize> runCount { getLoopRunCount(sections) };

    if(0.0f < runSeconds && (!runCount || static_cast<f32>(*runCount) * runSeconds > seconds))
    {
        const f32 run { std::floor(seconds / runSeconds) };
        const f32 inRun { seconds - run * runSeconds };
        const uSize step { std::min(static_cast<uSize>(inRun / loop._StepSeconds), loop._StepCount - 1) };
        const f32 progress { (inRun - static_cast<f32>(step) * loop._StepSeconds) / loop._StepSeconds };
        const uSize lastStep { loop._FirstStep + loop._StepCount - 1 };
        const Look from { 0 < step ? getStepLook(loop._FirstStep + step - 1) : (0.0f < run ? getStepLook(lastStep) : reached) };
        return blend(from, getStepLook(loop._FirstStep + step), Transitions::Ease(progress, settings._easing));
    }

    if(runCount && 0 < *runCount)
    {
        seconds -= static_cast<f32>(*runCount) * runSeconds;
        reached = getStepLook(loop._FirstStep + loop._StepCount - 1);
    }

    const Section& end { sections._End };
    const f32 endSeconds { end._StepSeconds * static_cast<f32>(end._StepCount) };

    if(endSeconds <= seconds)
        return std::nullopt;

    //The ending's last step goes to the glow's own look in the state shown by then.
    const uSize step { std::min(static_cast<uSize>(seconds / end._StepSeconds), end._StepCount - 1) };
    const f32 progress { (seconds - static_cast<f32>(step) * end._StepSeconds) / end._StepSeconds };
    const Look from { 0 == step ? reached : getStepLook(end._FirstStep + step - 1) };
    const Look to { end._StepCount - 1 == step ? Look {} : getStepLook(end._FirstStep + step) };
    return blend(from, to, Transitions::Ease(progress, settings._easing));
}

RetroFuturaGUI::Flash::Sections RetroFuturaGUI::Flash::getSections() const
{
    const Flash& settings { shown() }; //a flavor's flash until one of this one's setters was called
    const uSize stepCount { settings._opacities.size() };

    if(!settings._loop || settings._loop->_FirstStep > settings._loop->_LastStep || stepCount <= settings._loop->_LastStep)
    {
        return Sections
        {
            ._Start = getSection(0, stepCount - 1, settings._startTime),
            ._Loop = getSection(0, 0, settings._loopTime),
            ._End = getSection(stepCount - 1, 1, settings._endTime)
        };
    }

    return Sections
    {
        ._Start = getSection(0, settings._loop->_FirstStep, settings._startTime),
        ._Loop = getSection(settings._loop->_FirstStep, settings._loop->_LastStep - settings._loop->_FirstStep + 1, settings._loopTime),
        ._End = getSection(settings._loop->_LastStep + 1, stepCount - settings._loop->_LastStep - 1, settings._endTime)
    };
}

RetroFuturaGUI::Flash::Section RetroFuturaGUI::Flash::getSection(const uSize firstStep, const uSize stepCount, const std::chrono::milliseconds time)
{
    const f32 seconds { std::chrono::duration<f32>(time).count() };
    return Section { ._FirstStep = firstStep, ._StepCount = stepCount, ._StepSeconds = 0 < stepCount ? seconds / static_cast<f32>(stepCount) : 0.0f };
}

std::optional<uSize> RetroFuturaGUI::Flash::getLoopRunCount(const Sections& sections) const
{
    const Flash& settings { shown() }; //a flavor's flash until one of this one's setters was called
    const Section& loop { sections._Loop };
    const f32 runSeconds { loop._StepSeconds * static_cast<f32>(loop._StepCount) };

    if(0.0f >= runSeconds)
        return 0;

    if(_isInState)
    {
        if(0 == settings._repeatCount)
            return std::nullopt;

        return settings._repeatCount;
    }

    //The state ended: the iteration it ended in plays to its end, or one whole iteration if the loop hadn't started.
    const Section& start { sections._Start };
    const f32
        startSeconds { start._StepSeconds * static_cast<f32>(start._StepCount) },
        inLoop { std::chrono::duration<f32>(_stateEnd - _start).count() - startSeconds };
    const uSize startedRunCount { 0.0f > inLoop ? 1 : static_cast<uSize>(inLoop / runSeconds) + 1 };

    if(0 == settings._repeatCount)
        return startedRunCount;

    return std::min(settings._repeatCount, startedRunCount);
}

RetroFuturaGUI::Flash::Look RetroFuturaGUI::Flash::getStepLook(const uSize step) const
{
    const Flash& settings { shown() }; //a flavor's flash until one of this one's setters was called
    return Look
    {
        ._Opacity = settings._opacities[step],
        ._Weight = 1.0f,
        ._Width = settings._widths.size() > step ? settings._widths[step] : 0.0f
    };
}

RetroFuturaGUI::Flash::Look RetroFuturaGUI::Flash::blend(const Look& from, const Look& to, const f32 progress)
{
    //Each look lays its opacity over the glow's own alpha by its weight, so the blend's weight and opacity are their mix.
    const f32 weight { std::lerp(from._Weight, to._Weight, progress) };
    const f32 weightedOpacity { std::lerp(from._Weight * from._Opacity, to._Weight * to._Opacity, progress) };

    return Look
    {
        ._Opacity = 0.0f < weight ? weightedOpacity / weight : 0.0f,
        ._Weight = weight,
        ._Width = std::lerp(from._Width, to._Width, progress)
    };
}