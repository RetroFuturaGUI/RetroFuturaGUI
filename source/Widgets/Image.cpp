#include "Image.hpp"
#include "Surface.hpp"
#include "ResourceManager.hpp"

RetroFuturaGUI::Image::Image(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow, std::string_view imagePath)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Image;
    _plane = std::make_unique<Plane>(projection);
    useTransitions({ _plane.get() });

    if(!_plane)
        return;

    _plane->SetColors(_planeColors);

    if(imagePath.empty())
        return; //shows nothing until SetImage

    showTexture(ResourceManager::GetTexture(imagePath));
}

void RetroFuturaGUI::Image::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    FitGeometryToTexture();
}

void RetroFuturaGUI::Image::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);

    if(!_plane)
        return;

    _plane->SetPosition(position);
}

void RetroFuturaGUI::Image::SetImage(DecodedImage&& image)
{
    _decodedTexture = std::make_unique<Texture>(std::move(image));
    showTexture(_decodedTexture.get());
}

void RetroFuturaGUI::Image::ClearImage()
{
    showTexture(nullptr);
    _decodedTexture.reset();
}

void RetroFuturaGUI::Image::FitGeometryToTexture()
{
    if(!_plane)
        return;

    if(!_texture)
        return;

    if(0.0f >= _textureAspectRatio)
        return;

    //As wide as the box allows, then as tall as that width makes it, so a picture wider than the box shrinks instead of spilling out
    const f32 width { std::min(_size._X, _size._Y * _textureAspectRatio) };
    _plane->SetSize(Vector2(width, width / _textureAspectRatio));
}

void RetroFuturaGUI::Image::Draw()
{
    if(!_plane)
        return;

    if(!_texture)
        return;

    _plane->Draw();
}

u32 RetroFuturaGUI::Image::GetTextureID()
{
    if(!_texture)
        return 0;

    return _texture->GetID();
}

f32 RetroFuturaGUI::Image::GetAspectRatio() const
{
    return _textureAspectRatio;
}

RetroFuturaGUI::IntVector2 RetroFuturaGUI::Image::GetResolution() const
{
    if(!_texture)
        return IntVector2(0);

    return _texture->GetResolution();
}

void RetroFuturaGUI::Image::showTexture(Texture* texture)
{
    if(!_plane)
        return;

    _texture = texture;
    _textureAspectRatio = _texture ? _texture->GetAspectRatio() : 0.0f;
    _plane->SetBackgroundImageTextureID(_texture ? _texture->GetID() : 0);
    FitGeometryToTexture();
}
