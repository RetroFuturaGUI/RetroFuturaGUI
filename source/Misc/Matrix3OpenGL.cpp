#include "Matrix3.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <glm/matrix.hpp>

RetroFuturaGUI::Matrix3::Matrix3(const Vector3& first, const Vector3& second, const Vector3& third)
    : _matrix(first._X, first._Y, first._Z, second._X, second._Y, second._Z, third._X, third._Y, third._Z) {}

RetroFuturaGUI::Matrix3 RetroFuturaGUI::Matrix3::operator*(const Matrix3& right) const
{
    Matrix3 result {};
    result._matrix = _matrix * right._matrix;
    return result;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Matrix3::operator*(const Vector3& vector) const
{
    const glm::vec3 result { _matrix * glm::vec3(vector._X, vector._Y, vector._Z) };
    return Vector3(result.x, result.y, result.z);
}

bool RetroFuturaGUI::Matrix3::operator==(const Matrix3& other) const
{
    return _matrix == other._matrix;
}

RetroFuturaGUI::Matrix3 RetroFuturaGUI::Matrix3::GetInverse() const
{
    Matrix3 result {};
    result._matrix = glm::inverse(_matrix);
    return result;
}

RetroFuturaGUI::Matrix3 RetroFuturaGUI::Matrix3::GetTransposed() const
{
    Matrix3 result {};
    result._matrix = glm::transpose(_matrix);
    return result;
}

f32 RetroFuturaGUI::Matrix3::GetDeterminant() const
{
    return glm::determinant(_matrix);
}

f32 RetroFuturaGUI::Matrix3::GetValue(const uSize row, const uSize column) const
{
    return _matrix[static_cast<glm::length_t>(column)][static_cast<glm::length_t>(row)];
}

void RetroFuturaGUI::Matrix3::SetValue(const uSize row, const uSize column, const f32 value)
{
    _matrix[static_cast<glm::length_t>(column)][static_cast<glm::length_t>(row)] = value;
}

const f32* RetroFuturaGUI::Matrix3::GetData() const
{
    return glm::value_ptr(_matrix);
}