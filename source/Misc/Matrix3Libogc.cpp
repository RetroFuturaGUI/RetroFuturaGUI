#include "Matrix3.hpp"
#include <cstring>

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