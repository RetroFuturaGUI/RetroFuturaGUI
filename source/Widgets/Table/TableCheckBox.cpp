#include "TableCheckBox.hpp"
#include "ITableWidget.hpp"


RetroFuturaGUI::TableCheckBox::TableCheckBox(Table* parentTable, Projection* projection, CellCheckBox* style)
    : ITableWidget(parentTable, projection), _style(style)
{
    _tableWidgetID = TableWidgetTypeID::TableCheckBox;
}


void RetroFuturaGUI::TableCheckBox::Draw()
{
    if(!_style)
        return;

    Background& background { _style->GetBackground() };
    background.SetSize(_size.GetXY());
    background.SetPosition(_position);
    background.SetRotation(_rotation);
    background.Draw();

    Border& border { _style->GetBorder() };
    border.SetSize(_size.GetXY());
    border.SetPosition(_position + Vector3(0.0f, 0.0f, 0.01f));
    border.SetRotation(_rotation);
    border.Draw();

    if(!_isChecked)
        return;

    const f32
        inset { border.GetWidth() + _innerPadding },
        extent { _size._X > 2.0f * inset ? _size._X - 2.0f * inset : 0.0f };

    //One checkmark for every cell, so it moves to this cell. SvgTexture rebuilds a matrix only for a value that changed
    Icon& checkmark { _style->GetCheckmark() };
    checkmark.SetSize(Vector2(extent));
    checkmark.SetPosition(_position + Vector3(0.0f, 0.0f, 0.02f));
    checkmark.SetRotation(_rotation);
    checkmark.Draw();
}

void RetroFuturaGUI::TableCheckBox::SetSize(const Vector3& size)
{
    const f32
        shortest { size._X < size._Y ? size._X : size._Y },
        extent { shortest > _padding * 2.0f ? shortest - _padding * 2.0f : 0.0f };

    ITableWidget::SetSize(Vector3(extent, extent, size._Z));
}

void RetroFuturaGUI::TableCheckBox::SetPosition(const Vector3& position)
{
    ITableWidget::SetPosition(position);
}

void RetroFuturaGUI::TableCheckBox::SetRotation(const Vector3& rotation)
{
    ITableWidget::SetRotation(rotation);
}

void RetroFuturaGUI::TableCheckBox::SetPadding(const f32 padding)
{
    _padding = 0.0f < padding ? padding : 0.0f;
}

f32 RetroFuturaGUI::TableCheckBox::GetPadding() const
{
    return _padding;
}

void RetroFuturaGUI::TableCheckBox::SetInnerPadding(const f32 padding)
{
    _innerPadding = 0.0f < padding ? padding : 0.0f;
}

f32 RetroFuturaGUI::TableCheckBox::GetInnerPadding() const
{
    return _innerPadding;
}

void RetroFuturaGUI::TableCheckBox::SetValue(const bool value)
{
    _isChecked = value;
}

bool RetroFuturaGUI::TableCheckBox::GetValue() const
{
    return _isChecked;
}