#include "Matrix3.hpp"
#include <glm/gtc/type_ptr.hpp>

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

const f32* RetroFuturaGUI::Matrix3::GetData() const
{
    return glm::value_ptr(_matrix);
}