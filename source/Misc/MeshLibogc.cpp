#include "Mesh.hpp"
#include "GxDraw.hpp"
#include "Shader.hpp"

RetroFuturaGUI::Mesh::Mesh(std::string_view name, std::string_view objectName, const GxGeometry& geometry, const Vector3& boundsMin, const Vector3& boundsMax, std::vector<MeshTexture> textures, const Vector4& color)
    : _name(name), _objectName(objectName), _geometry(geometry), _textures(std::move(textures)), _boundsMin(boundsMin), _boundsMax(boundsMax), _color(color)
{
}

//Its geometry lies in the program and its textures are borrowed, so there is nothing to hand over or free
RetroFuturaGUI::Mesh::Mesh(Mesh&&) noexcept = default;
RetroFuturaGUI::Mesh& RetroFuturaGUI::Mesh::operator=(Mesh&&) noexcept = default;
RetroFuturaGUI::Mesh::~Mesh() = default;

void RetroFuturaGUI::Mesh::Draw(const Matrix4& projection, const Matrix4& position, const Matrix4& rotation, const Matrix4& scaling, const MeshPaint& paint)
{
    //As Texture.fs colors it
    const ITexture* texture { findTexture(paint) };
    const Vector4 tint { paint._Color.value_or(Vector4(1.0f)) };
    const bool showsMaterial { paint._UsesTexture && !texture };

    GxDraw::DrawGeometry
    (
        projection,
        Matrix4(Shader::GetDrawFrame()) * position * rotation * scaling,
        _geometry,
        texture ? texture->GetID() : 0,
        showsMaterial ? _color * tint : tint
    );
}