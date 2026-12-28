#include "SvgTexture.hpp"
#include "GxDraw.hpp"
#include "GxFill.hpp"
#include "GxTextures.hpp"
#include "Shader.hpp"
#include <print>

//The console reads no SVGs. Its icons are pictures of what the SVG covers (tools/icon_masks). Its source is such a picture and the whole drawing takes one fill
RetroFuturaGUI::SvgTexture::SvgTexture(std::string_view source, std::string_view name, const bool flipVertically, Projection* projection, IntVector2)
    : _verticallyFlipped(flipVertically), _path(name), _projection(projection)
{
    const u32 mask { GxTextures::CreateConverted(std::span(reinterpret_cast<const u8*>(source.data()), source.size())) };

    if(0 == mask)
    {
        std::println("Error loading icon: {}", _path);
        return;
    }

    _resolution = GxTextures::GetSize(mask);
    _aspectRatio = static_cast<f32>(_resolution._X) / static_cast<f32>(_resolution._Y);
    _layers.push_back(PathLayer { ._MaskTextureId = mask, ._Fill = SvgPathFill { ._Colors = { Vector4(1.0f) } } }); //white until a fill is set
}

RetroFuturaGUI::SvgTexture::~SvgTexture()
{
    releaseGPUResources();
}

void RetroFuturaGUI::SvgTexture::releaseGPUResources()
{
    for(const PathLayer& layer : _layers)
        GxTextures::Delete(layer._MaskTextureId);
}

void RetroFuturaGUI::SvgTexture::Draw()
{
    if(!_projection)
        return;

    const f32 seconds { _stepClock.TakeSeconds() };

    for(PathLayer& layer : _layers)
        drawMaskedLayer(layer, seconds);
}

void RetroFuturaGUI::SvgTexture::drawMaskedLayer(PathLayer& layer, const f32 seconds)
{
    if(!_projection)
        return;

    SvgPathFill& fill { layer._Fill };

    if(fill._Colors.empty())
        return;

    if(FillType::Solid != fill._FillType)
    {
        fill._GradientOffset = StepClock::Wrap(fill._GradientOffset, fill._GradientAnimationSpeed * seconds, 1.0f);
        fill._GradientDegree = StepClock::Wrap(fill._GradientDegree, fill._GradientRotationSpeed * seconds, 360.0f);
    }

    GxDraw::DrawShape
    (
        _projection->GetProjectionMatrix(),
        Matrix4(Shader::GetDrawFrame()) * _translationMatrix * _rotationMatrix,
        _size,
        GxDraw::Outline {},
        GxFill
        {
            ._Type = fill._FillType,
            ._Colors = fill._Colors,
            ._Offset = fill._GradientOffset,
            ._Degree = fill._GradientDegree,
            ._Mask = GxMask { ._Texture = layer._MaskTextureId }
        }
    );
}

//The picture has no paths to tell apart. Every name means all of it
void RetroFuturaGUI::SvgTexture::SetPathFill(std::string_view, const SvgPathFill& fill)
{
    for(PathLayer& layer : _layers)
        layer._Fill = fill;
}

//The picture has one resolution
void RetroFuturaGUI::SvgTexture::Rasterize(IntVector2)
{
}