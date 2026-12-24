#include "Matrix4.hpp"

RetroFuturaGUI::Matrix4::Matrix4(const glm::mat4& matrix)
{
    for(glm::length_t row { 0 }; 4 > row; ++row)
        for(glm::length_t column { 0 }; 4 > column; ++column)
            _matrix[row][column] = matrix[column][row];
}

RetroFuturaGUI::Matrix4::operator glm::mat4() const
{
    glm::mat4 matrix { 1.0f };

    for(glm::length_t row { 0 }; 4 > row; ++row)
        for(glm::length_t column { 0 }; 4 > column; ++column)
            matrix[column][row] = _matrix[row][column];

    return matrix;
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