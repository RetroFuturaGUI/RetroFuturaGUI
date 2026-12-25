#include "ITableWidget.hpp"

RetroFuturaGUI::ITableWidget::ITableWidget(Table* parentTable, Projection* projection)
    : _parentTable(parentTable), _projection(projection)
{

}

void RetroFuturaGUI::ITableWidget::SetSize(const Vector3& size)
{
    _size = size;
}

void RetroFuturaGUI::ITableWidget::SetPosition(const Vector3& position)
{
    _position = position;
}

void RetroFuturaGUI::ITableWidget::SetRotation(const Vector3& rotation)
{
    _rotation = rotation;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::ITableWidget::GetSize() const
{
    return _size;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::ITableWidget::GetPosition() const
{
    return _position;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::ITableWidget::GetRotation() const
{
    return _rotation;
}