#include "Matrix3.hpp"
#include <algorithm>
#include <cstring>

RetroFuturaGUI::Matrix3::Matrix3(const Vector3& first, const Vector3& second, const Vector3& third)
    : _matrix { { first._X, second._X, third._X }, { first._Y, second._Y, third._Y }, { first._Z, second._Z, third._Z } } {}

RetroFuturaGUI::Matrix3::Matrix3(const Mtx33& matrix)
{
    std::memcpy(_matrix, matrix, sizeof(Mtx33));
}

RetroFuturaGUI::Matrix3 RetroFuturaGUI::Matrix3::operator*(const Matrix3& right) const
{
    Matrix3 result {};

    for(uSize row { 0 }; 3 > row; ++row)
        for(uSize column { 0 }; 3 > column; ++column)
            result._matrix[row][column] = _matrix[row][0] * right._matrix[0][column] + _matrix[row][1] * right._matrix[1][column] + _matrix[row][2] * right._matrix[2][column];

    return result;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Matrix3::operator*(const Vector3& vector) const
{
    Vector3 result {};

    for(uSize row { 0 }; 3 > row; ++row)
        result._Data[row] = _matrix[row][0] * vector._X + _matrix[row][1] * vector._Y + _matrix[row][2] * vector._Z;

    return result;
}

bool RetroFuturaGUI::Matrix3::operator==(const Matrix3& other) const
{
    return std::equal(GetData(), GetData() + 9, other.GetData());
}

RetroFuturaGUI::Matrix3 RetroFuturaGUI::Matrix3::GetInverse() const
{
    const Vector3
        first { _matrix[0][0], _matrix[1][0], _matrix[2][0] },
        second { _matrix[0][1], _matrix[1][1], _matrix[2][1] },
        third { _matrix[0][2], _matrix[1][2], _matrix[2][2] };
    const f32 factor { 1.0f / GetDeterminant() };

    //Each row stands upright on the two columns it leaves at 0
    return Matrix3(second.CrossProduct(third) * factor, third.CrossProduct(first) * factor, first.CrossProduct(second) * factor).GetTransposed();
}

RetroFuturaGUI::Matrix3 RetroFuturaGUI::Matrix3::GetTransposed() const
{
    Matrix3 result {};

    for(uSize row { 0 }; 3 > row; ++row)
        for(uSize column { 0 }; 3 > column; ++column)
            result._matrix[row][column] = _matrix[column][row];

    return result;
}

f32 RetroFuturaGUI::Matrix3::GetDeterminant() const
{
    return _matrix[0][0] * (_matrix[1][1] * _matrix[2][2] - _matrix[1][2] * _matrix[2][1])
        - _matrix[0][1] * (_matrix[1][0] * _matrix[2][2] - _matrix[1][2] * _matrix[2][0])
        + _matrix[0][2] * (_matrix[1][0] * _matrix[2][1] - _matrix[1][1] * _matrix[2][0]);
}

f32 RetroFuturaGUI::Matrix3::GetValue(const uSize row, const uSize column) const
{
    return _matrix[row][column];
}

void RetroFuturaGUI::Matrix3::SetValue(const uSize row, const uSize column, const f32 value)
{
    _matrix[row][column] = value;
}

const f32* RetroFuturaGUI::Matrix3::GetData() const
{
    return &_matrix[0][0];
}

Mtx33P RetroFuturaGUI::Matrix3::GetMtx33()
{
    return _matrix;
}

const f32 (*RetroFuturaGUI::Matrix3::GetMtx33() const)[3]
{
    return _matrix;
}