#include "ColorField.hpp"
#include <cmath>

RetroFuturaGUI::ColorField::ColorField(Projection* projection)
    : IRectangle(projection)
{
}

void RetroFuturaGUI::ColorField::SetShape(const ColorFieldShape shape)
{
    _shape = shape;
}

void RetroFuturaGUI::ColorField::SetBrightness(const f32 brightness)
{
    _brightness = brightness;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::ColorField::GetHueColor(const f32 hue)
{
    //Each channel is full for a third of the hue circle, fades over a sixth on both sides, and is off for the rest
    const auto getChannel = [hue](const f32 offset)
    {
        const f32 sector { hue * 6.0f + offset };
        return std::abs(sector - 6.0f * std::floor(sector / 6.0f) - 3.0f) - 1.0f;
    };
    return Vector3::Clamp(Vector3(getChannel(0.0f), getChannel(4.0f), getChannel(2.0f)), Vector3(0.0f), Vector3(1.0f));
}