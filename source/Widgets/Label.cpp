#include "Label.hpp"
#include "Surface.hpp"
#include "StylingManager.hpp"

RetroFuturaGUI::Label::Label(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Label;
    useFlavors(nullptr, nullptr, &_text);
    _text.SetTransitionSettings(&_transitionSettings);
}

void RetroFuturaGUI::Label::Draw()
{
    _text.Draw();
}

void RetroFuturaGUI::Label::applyColors(const ColorState state)
{
    _text.SetColorState(ColorState::Selected == state ? ColorState::Enabled : state); //a label can't be selected.
}

void RetroFuturaGUI::Label::applySize(const glm::vec3& size)
{
    IWidget::applySize(size);

    _text.SetSize(glm::vec2(size.x, size.y));
}

void RetroFuturaGUI::Label::applyPosition(const glm::vec3& position)
{
    IWidget::applyPosition(position);

    _text.SetPosition(position);
}

RetroFuturaGUI::WidgetText& RetroFuturaGUI::Label::GetText()
{
    return _text;
}

const RetroFuturaGUI::WidgetText& RetroFuturaGUI::Label::GetText() const
{
    return _text;
}

void RetroFuturaGUI::Label::SetScrollSpeed(const f32 pixelsPerSecond)
{
    _ownScrollSpeed = pixelsPerSecond;
    resolveWidgetSettings();
}

void RetroFuturaGUI::Label::ResetScrollSpeed()
{
    _ownScrollSpeed.reset();
    resolveWidgetSettings();
}

f32 RetroFuturaGUI::Label::GetScrollSpeed() const
{
    return _text.GetElement().GetScrollSpeed();
}

void RetroFuturaGUI::Label::EnableScrollRepeat(const bool enable)
{
    _ownScrollRepeat = enable;
    resolveWidgetSettings();
}

void RetroFuturaGUI::Label::ResetScrollRepeat()
{
    _ownScrollRepeat.reset();
    resolveWidgetSettings();
}

bool RetroFuturaGUI::Label::IsScrollRepeatEnabled() const
{
    return _text.GetElement().IsScrollRepeatEnabled();
}

void RetroFuturaGUI::Label::SetScrollRepeatGap(const f32 gap)
{
    _ownScrollRepeatGap = gap;
    resolveWidgetSettings();
}

void RetroFuturaGUI::Label::ResetScrollRepeatGap()
{
    _ownScrollRepeatGap.reset();
    resolveWidgetSettings();
}

f32 RetroFuturaGUI::Label::GetScrollRepeatGap() const
{
    return _text.GetElement().GetScrollRepeatGap();
}

void RetroFuturaGUI::Label::EnableScrollWhenCut(const bool enable)
{
    _ownScrollWhenCut = enable;
    resolveWidgetSettings();
}

void RetroFuturaGUI::Label::ResetScrollWhenCut()
{
    _ownScrollWhenCut.reset();
    resolveWidgetSettings();
}

bool RetroFuturaGUI::Label::IsScrollWhenCutEnabled() const
{
    return _text.GetElement().IsScrollWhenCutEnabled();
}

void RetroFuturaGUI::Label::resolveWidgetSettings()
{
    const std::optional<f32>
        speed { _ownScrollSpeed ? _ownScrollSpeed : StylingManager::FindFirst<std::optional<f32>>(_flavorHashes, [](const Flavor& flavor) -> const std::optional<f32>& { return flavor.GetScrollSpeed(); }) },
        gap { _ownScrollRepeatGap ? _ownScrollRepeatGap : StylingManager::FindFirst<std::optional<f32>>(_flavorHashes, [](const Flavor& flavor) -> const std::optional<f32>& { return flavor.GetScrollRepeatGap(); }) };
    const std::optional<bool>
        repeat { _ownScrollRepeat ? _ownScrollRepeat : StylingManager::FindFirst<std::optional<bool>>(_flavorHashes, [](const Flavor& flavor) -> const std::optional<bool>& { return flavor.GetScrollRepeat(); }) },
        whenCut { _ownScrollWhenCut ? _ownScrollWhenCut : StylingManager::FindFirst<std::optional<bool>>(_flavorHashes, [](const Flavor& flavor) -> const std::optional<bool>& { return flavor.GetScrollWhenCut(); }) };

    Text& text { _text.GetElement() };
    text.SetScrollSpeed(speed.value_or(0.0f));
    text.EnableScrollRepeat(repeat.value_or(false));
    text.SetScrollRepeatGap(gap.value_or(0.0f));
    text.EnableScrollWhenCut(whenCut.value_or(false));
}