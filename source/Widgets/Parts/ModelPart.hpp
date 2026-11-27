#pragma once
#include "IncludeHelper.hpp"
#include "Motion.hpp"
#include <string>
#include <string_view>

namespace RetroFuturaGUI
{
    /// @brief The meshes of a Model that its file groups under one name, an OBJ's object for instance, turning on their own
    ///        around the middle of the box around them, whichever way the Model turns. Reached by Model::GetPart:
    ///        model.GetPart("Reel_Left")->RotateZ({ ._From = 0.0f, ._To = 360.0f, ._Speed = 120.0f }). Its motions are this
    ///        Model's own, whichever others show its file
    class ModelPart final
    {
    public:
        /// @brief The part of the given name, turning around the center, in the model file's units
        ModelPart(std::string_view name, const glm::vec3& center);
        ModelPart(const ModelPart&) = delete;
        ModelPart(ModelPart&&) = delete;
        auto operator =(const ModelPart&) = delete;
        auto operator =(ModelPart&&) = delete;
        ~ModelPart() = default;

        /// @brief Returns the name the model file gives the part
        const std::string& GetName() const;

        /// @brief Turns the part around one of its own axes between two angles, in degrees, run after run, as IWidget::RotateZ
        ///        turns a widget. A motion replaces one along the same axis
        void RotateX(const MotionRun& run);
        void RotateY(const MotionRun& run);
        void RotateZ(const MotionRun& run);

        /// @brief Holds the part's motions where they are, and resumes them from there
        void StopMotions();
        void StartMotions();

        /// @brief Returns whether the part's motions are held
        bool AreMotionsStopped() const;

    private:
        friend class Model; //draws its meshes where it places them

        /// @brief Where the part's meshes lie now within the model, in the model file's units. Turned by its motions around its center
        glm::mat4 getPlacement() const;

        std::string _name {};
        glm::vec3 _center { 0.0f };
        Motions _motions {};
    };
}