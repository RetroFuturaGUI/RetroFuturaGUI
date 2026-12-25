#include "Matrix4.hpp"
#include <algorithm>

RetroFuturaGUI::Matrix4::Matrix4(const Vector4& first, const Vector4& second, const Vector4& third, const Vector4& fourth)
    : _matrix
    {
        { first._X, second._X, third._X, fourth._X },
        { first._Y, second._Y, third._Y, fourth._Y },
        { first._Z, second._Z, third._Z, fourth._Z },
        { first._W, second._W, third._W, fourth._W }
    } {}

RetroFuturaGUI::Matrix4::Matrix4(const Matrix3& matrix)
{
    for(uSize row { 0 }; 3 > row; ++row)
        for(uSize column { 0 }; 3 > column; ++column)
            _matrix[row][column] = matrix.GetValue(row, column);
}

RetroFuturaGUI::Matrix4::Matrix4(const Mtx44& matrix)
{
    guMtx44Copy(matrix, _matrix);
}

RetroFuturaGUI::Matrix4::Matrix4(const Mtx& matrix)
{
    guMtxCopy(matrix, _matrix);
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::Translation(const Vector3& offset)
{
    Matrix4 result {};
    guMtxTrans(result._matrix, offset._X, offset._Y, offset._Z);
    return result;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::Scaling(const Vector3& factors)
{
    Matrix4 result {};
    guMtxScale(result._matrix, factors._X, factors._Y, factors._Z);
    return result;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::Rotation(const Vector3& degrees)
{
    Mtx
        aroundX,
        aroundY,
        aroundZ,
        aroundZAndY;
    guMtxRotDeg(aroundX, 'x', degrees._X);
    guMtxRotDeg(aroundY, 'y', degrees._Y);
    guMtxRotDeg(aroundZ, 'z', degrees._Z);
    guMtxConcat(aroundZ, aroundY, aroundZAndY);
    Matrix4 result {};
    guMtxConcat(aroundZAndY, aroundX, result._matrix);
    return result;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::operator*(const Matrix4& right) const
{
    Matrix4 result {};
    guMtx44Concat(_matrix, right._matrix, result._matrix);
    return result;
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::Matrix4::operator*(const Vector4& vector) const
{
    Vector4 result {};

    for(uSize row { 0 }; 4 > row; ++row)
        result._Data[row] = _matrix[row][0] * vector._X + _matrix[row][1] * vector._Y + _matrix[row][2] * vector._Z + _matrix[row][3] * vector._W;

    return result;
}

bool RetroFuturaGUI::Matrix4::operator==(const Matrix4& other) const
{
    return std::equal(GetData(), GetData() + 16, other.GetData());
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::GetInverse() const
{
    Matrix4 result {};
    guMtx44Inverse(_matrix, result._matrix);
    return result;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::GetTransposed() const
{
    Matrix4 result {};

    for(uSize row { 0 }; 4 > row; ++row)
        for(uSize column { 0 }; 4 > column; ++column)
            result._matrix[row][column] = _matrix[column][row];

    return result;
}

f32 RetroFuturaGUI::Matrix4::GetValue(const uSize row, const uSize column) const
{
    return _matrix[row][column];
}

void RetroFuturaGUI::Matrix4::SetValue(const uSize row, const uSize column, const f32 value)
{
    _matrix[row][column] = value;
}

const f32* RetroFuturaGUI::Matrix4::GetData() const
{
    return &_matrix[0][0];
}

MtxP RetroFuturaGUI::Matrix4::GetMtx()
{
    return _matrix;
}

const f32 (*RetroFuturaGUI::Matrix4::GetMtx() const)[4]
{
    return _matrix;
}