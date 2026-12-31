#include "Mesh.hpp"

void RetroFuturaGUI::Mesh::Draw(const Matrix4& projection, const Matrix4& position, const Matrix4& rotation, const Matrix4& scaling)
{
    Draw(projection, position, rotation, scaling, MeshPaint {});
}

const std::string& RetroFuturaGUI::Mesh::GetName() const
{
    return _name;
}

const std::string& RetroFuturaGUI::Mesh::GetObjectName() const
{
    return _objectName;
}

RetroFuturaGUI::MeshVertexLayout RetroFuturaGUI::Mesh::GetVertexLayout() const
{
    return _vertexLayout;
}

const RetroFuturaGUI::Vector3& RetroFuturaGUI::Mesh::GetBoundsMin() const
{
    return _boundsMin;
}

const RetroFuturaGUI::Vector3& RetroFuturaGUI::Mesh::GetBoundsMax() const
{
    return _boundsMax;
}

void RetroFuturaGUI::Mesh::SetFill(const SvgPathFill& fill)
{
    _fill = fill;
}

void RetroFuturaGUI::Mesh::ClearFill()
{
    _fill.reset();
}

RetroFuturaGUI::ITexture* RetroFuturaGUI::Mesh::findTexture(const MeshPaint& paint) const
{
    if(!paint._UsesTexture)
        return nullptr;

    for(const MeshTexture& meshTexture : _textures)
    {
        if("texture_diffuse" == meshTexture._Type && meshTexture._Texture)
            return meshTexture._Texture;
    }

    return nullptr;
}