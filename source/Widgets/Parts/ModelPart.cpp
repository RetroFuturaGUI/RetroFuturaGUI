#include "ModelPart.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

RetroFuturaGUI::ModelPart::ModelPart(std::string_view name, const glm::vec3& center)
    : _name(name), _center(center)
{
}

const std::string& RetroFuturaGUI::ModelPart::GetName() const
{
    return _name;
}

void RetroFuturaGUI::ModelPart::RotateX(const MotionRun& run)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::X, run);
}

void RetroFuturaGUI::ModelPart::RotateY(const MotionRun& run)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::Y, run);
}

void RetroFuturaGUI::ModelPart::RotateZ(const MotionRun& run)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::Z, run);
}

void RetroFuturaGUI::ModelPart::StopMotions()
{
    _motions.Pause();
}

void RetroFuturaGUI::ModelPart::StartMotions()
{
    _motions.Resume();
}

bool RetroFuturaGUI::ModelPart::AreMotionsStopped() const
{
    return _motions.IsPaused();
}

glm::mat4 RetroFuturaGUI::ModelPart::getPlacement() const
{
    if(!_motions.Has(MotionKind::Rotate))
        return glm::mat4(1.0f);

    const glm::quat rotation { glm::radians(_motions.ApplyRotation(glm::vec3(0.0f))) };
    return glm::translate(glm::mat4(1.0f), _center) * glm::mat4_cast(rotation) * glm::translate(glm::mat4(1.0f), -_center);
}