#include "Matrix2.hpp"
#include <glm/gtc/type_ptr.hpp>

RetroFuturaGUI::Matrix2 RetroFuturaGUI::Matrix2::operator*(const Matrix2& right) const
{
    Matrix2 result {};
    result._matrix = _matrix * right._matrix;
    return result;
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Matrix2::operator*(const Vector2& vector) const
{
    const glm::vec2 result { _matrix * glm::vec2(vector._X, vector._Y) };
    return Vector2(result.x, result.y);
}

const f32* RetroFuturaGUI::Matrix2::GetData() const
{
    return glm::value_ptr(_matrix);
}