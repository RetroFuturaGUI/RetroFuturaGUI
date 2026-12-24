#include "Matrix2.hpp"

RetroFuturaGUI::Matrix2 RetroFuturaGUI::Matrix2::operator*(const Matrix2& right) const
{
    Matrix2 result {};

    for(uSize row { 0 }; 2 > row; ++row)
        for(uSize column { 0 }; 2 > column; ++column)
            result._matrix[row][column] = _matrix[row][0] * right._matrix[0][column] + _matrix[row][1] * right._matrix[1][column];

    return result;
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Matrix2::operator*(const Vector2& vector) const
{
    Vector2 result {};

    for(uSize row { 0 }; 2 > row; ++row)
        result._Data[row] = _matrix[row][0] * vector._X + _matrix[row][1] * vector._Y;

    return result;
}

const f32* RetroFuturaGUI::Matrix2::GetData() const
{
    return &_matrix[0][0];
}