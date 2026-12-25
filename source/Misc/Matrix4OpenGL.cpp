#include "Matrix4.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

RetroFuturaGUI::Matrix4::Matrix4(const Vector4& first, const Vector4& second, const Vector4& third, const Vector4& fourth)
    : _matrix(first._X, first._Y, first._Z, first._W, second._X, second._Y, second._Z, second._W,
        third._X, third._Y, third._Z, third._W, fourth._X, fourth._Y, fourth._Z, fourth._W) {}

RetroFuturaGUI::Matrix4::Matrix4(const Matrix3& matrix)
    : _matrix(static_cast<const glm::mat3&>(matrix)) {}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::Translation(const Vector3& offset)
{
    Matrix4 result {};
    result._matrix = glm::translate(glm::mat4(1.0f), glm::vec3(offset._X, offset._Y, offset._Z));
    return result;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::Scaling(const Vector3& factors)
{
    Matrix4 result {};
    result._matrix = glm::scale(glm::mat4(1.0f), glm::vec3(factors._X, factors._Y, factors._Z));
    return result;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::Rotation(const Vector3& degrees)
{
    const glm::vec3 radians { glm::radians(glm::vec3(degrees._X, degrees._Y, degrees._Z)) };
    Matrix4 result {};
    result._matrix = glm::rotate(glm::mat4(1.0f), radians.z, glm::vec3(0.0f, 0.0f, 1.0f))
        * glm::rotate(glm::mat4(1.0f), radians.y, glm::vec3(0.0f, 1.0f, 0.0f))
        * glm::rotate(glm::mat4(1.0f), radians.x, glm::vec3(1.0f, 0.0f, 0.0f));
    return result;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::operator*(const Matrix4& right) const
{
    Matrix4 result {};
    result._matrix = _matrix * right._matrix;
    return result;
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::Matrix4::operator*(const Vector4& vector) const
{
    const glm::vec4 result { _matrix * glm::vec4(vector._X, vector._Y, vector._Z, vector._W) };
    return Vector4(result.x, result.y, result.z, result.w);
}

bool RetroFuturaGUI::Matrix4::operator==(const Matrix4& other) const
{
    return _matrix == other._matrix;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::GetInverse() const
{
    Matrix4 result {};
    result._matrix = glm::inverse(_matrix);
    return result;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::GetTransposed() const
{
    Matrix4 result {};
    result._matrix = glm::transpose(_matrix);
    return result;
}

f32 RetroFuturaGUI::Matrix4::GetValue(const uSize row, const uSize column) const
{
    return _matrix[static_cast<glm::length_t>(column)][static_cast<glm::length_t>(row)];
}

void RetroFuturaGUI::Matrix4::SetValue(const uSize row, const uSize column, const f32 value)
{
    _matrix[static_cast<glm::length_t>(column)][static_cast<glm::length_t>(row)] = value;
}

const f32* RetroFuturaGUI::Matrix4::GetData() const
{
    return glm::value_ptr(_matrix);
}