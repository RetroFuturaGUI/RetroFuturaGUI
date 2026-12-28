#include "SvgTexture.hpp"

void RetroFuturaGUI::SvgTexture::SetSize(const Vector2& size)
{
    if(size == _size)
        return;

    _size = size;
    _scalingMatrix = Matrix4::Scaling(Vector3(size, 1.0f));
}

void RetroFuturaGUI::SvgTexture::SetPosition(const Vector3& position)
{
    if(position == _position)
        return;

    _position = position;
    _translationMatrix = Matrix4::Translation(position);
}

void RetroFuturaGUI::SvgTexture::SetRotation(const Vector3& rotation)
{
    if(rotation == _rotation)
        return;

    _rotation = rotation;
    _rotationMatrix = Matrix4::Rotation(rotation);
}

const std::vector<RetroFuturaGUI::SvgPathInfo>& RetroFuturaGUI::SvgTexture::GetNamedPaths() const
{
    return _pathInfoCache;
}

RetroFuturaGUI::IntVector2 RetroFuturaGUI::SvgTexture::GetResolution() const
{
    return _resolution;
}

f32 RetroFuturaGUI::SvgTexture::GetAspectRatio() const
{
    return _aspectRatio;
}

bool RetroFuturaGUI::SvgTexture::IsTextureVerticallyFlipped() const
{
    return _verticallyFlipped;
}

u32 RetroFuturaGUI::SvgTexture::GetBaseLayerTextureID() const
{
    return _baseLayerTextureId;
}