#include "TableScrollBars.hpp"
#include <algorithm>

RetroFuturaGUI::TableScrollBars::TableScrollBars(Table& table, Slider* vertical, Slider* horizontal) :
    _table(&table),
    _vertical(makeBar(vertical, IRangedValue::Orientation::Vertical, IRangedValue::TrackDirection::Inverted)), //unscrolled at the top
    _horizontal(makeBar(horizontal, IRangedValue::Orientation::Horizontal, IRangedValue::TrackDirection::Normal))
{
}

void RetroFuturaGUI::TableScrollBars::Follow()
{
    Table* table { _table.Get() };

    if(!table)
        return;

    const Vector2
        scroll { table->GetScrollPosition() },
        maxScroll { table->GetMaxScroll() },
        extent { table->GetContentExtent() };
    const f32
        movedDown { followBar(_vertical, scroll._Y, maxScroll._Y, extent._Y) },
        movedAcross { followBar(_horizontal, scroll._X, maxScroll._X, extent._X) };

    if(0.0f <= movedDown)
        table->SetVerticalScrollPosition(movedDown);

    if(0.0f <= movedAcross)
        table->SetHorizontalScrollPosition(movedAcross);
}

bool RetroFuturaGUI::TableScrollBars::IsOverflowing(const bool vertical) const
{
    const Table* table { _table.Get() };

    if(!table)
        return false;

    const Vector2 maxScroll { table->GetMaxScroll() };
    return 0.0f < (vertical ? maxScroll._Y : maxScroll._X);
}

f32 RetroFuturaGUI::TableScrollBars::followBar(Bar& bar, const f32 scroll, const f32 maxScroll, const f32 extent)
{
    Slider* slider { bar._Slider.Get() };

    if(!slider)
        return -1.0f;

    keepShape(bar, *slider);
    const bool fits { 0.0f >= maxScroll };

    //A range of zero would leave the indicator nowhere to go, so content that fits keeps one and disables the slider
    const f32
        max { fits ? 1.0f : maxScroll },
        share { fits ? 100.0f : std::max(100.0f * (extent - maxScroll) / extent, _minimumShare) };

    if(max != bar._ShownMax)
    {
        slider->SetMaxValue<f32>(max);
        bar._ShownMax = max;
        bar._ShownValue = slider->GetValue<f32>(); //the new range clamps the value, which the user didn't move
    }

    if(fits == slider->IsEnabled())
        slider->SetEnabled(!fits, false);

    if(share != bar._ShownShare)
    {
        slider->GetIndicator().SetSize(Vector2(share, 100.0f), ElementSizing::Percent);
        bar._ShownShare = share;
    }

    const f32 value { slider->GetValue<f32>() };

    if(value != bar._ShownValue)
    {
        bar._ShownValue = value;
        return value;
    }

    const f32 target { fits ? 0.0f : std::clamp(scroll, 0.0f, maxScroll) };

    if(target != value)
        slider->SetValue<f32>(target, false);

    bar._ShownValue = slider->GetValue<f32>();
    return -1.0f;
}

RetroFuturaGUI::TableScrollBars::Bar RetroFuturaGUI::TableScrollBars::makeBar(Slider* slider, const IRangedValue::Orientation orientation, const IRangedValue::TrackDirection direction)
{
    const Bar bar { ._Slider = slider, ._Orientation = orientation, ._Direction = direction };

    if(!slider)
        return bar;

    keepShape(bar, *slider);
    slider->SetMaxValue<f32>(1.0f);
    slider->SetValue<f32>(0.0f, false); //sets the value type too, so it comes after the range
    return bar;
}

void RetroFuturaGUI::TableScrollBars::keepShape(const Bar& bar, Slider& slider)
{
    if(bar._Orientation != slider.GetOrientation())
        slider.SetOrientation(bar._Orientation);

    if(bar._Direction != slider.GetTrackDirection())
        slider.SetTrackDirection(bar._Direction);

    if(0.0f != slider.GetMinValue<f32>())
        slider.SetMinValue<f32>(0.0f);
}