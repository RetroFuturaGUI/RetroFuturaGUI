#pragma once
#include "IncludeHelper.hpp"
#include "IClickable.hpp"
#include "Motion.hpp"
#include "Transition.hpp"
#include "Wireframe.hpp"
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    class ModelMeshReference;

    /// @brief The meshes of a Model that its file groups under one name, an OBJ's object or a glTF node, set on their own:
    ///        moved, turned and scaled by motions around the middle of the box around them, shown or hidden, placed within the
    ///        model, with a wireframe of their own, hovered and clicked. Reached by Model::GetMesh:
    ///        model.GetMesh("Reel_Left")->RotateZ({ ._From = 0.0f, ._To = 360.0f, ._Speed = 120.0f }). It is this Model's own,
    ///        whichever others show its file, and lasts until the model loads another file or goes (ModelMeshReference)
    class ModelMesh final : public IClickable
    {
    public:
        /// @brief The mesh of the given name, turning and scaling around the center, in the model file's units. Its wireframe
        ///        fades over the model's transitions
        ModelMesh(std::string_view name, const glm::vec3& center, const TransitionSettings* transitionSettings);
        ModelMesh(const ModelMesh&) = delete;
        ModelMesh(ModelMesh&&) = delete;
        auto operator =(const ModelMesh&) = delete;
        auto operator =(ModelMesh&&) = delete;
        ~ModelMesh() = default;

        /// @brief Returns the name the model file gives the mesh
        const std::string& GetName() const;

        /// @brief Shows or hides the mesh. A hidden mesh isn't drawn and takes no pointer. Shown by default
        /// @bechaml setter
        /// @bechaml name Shown
        void Show(const bool show);
        bool IsShown() const;

        /// @brief Moves the mesh from where the file puts it, in the model file's units, so it scales with the model's size
        void SetPosition(const glm::vec3& position);
        const glm::vec3& GetPosition() const;

        /// @brief Turns the mesh around the middle of the box around it, in degrees, in the Z * Y * X order widgets turn in
        void SetRotation(const glm::vec3& rotation);
        const glm::vec3& GetRotation() const;

        /// @brief Scales the mesh around the middle of the box around it, a factor per axis. 1 by default
        void SetSize(const glm::vec3& size);
        const glm::vec3& GetSize() const;

        /// @brief Turns the mesh around one of its own axes between two angles, in degrees, run after run, as IWidget::RotateZ
        ///        turns a widget, counted from its rotation. With a state the motion runs while the mesh is in it: hovered or
        ///        clicked itself
        /// @bechaml setter
        void RotateX(const MotionRun& run);
        /// @bechaml setter
        void RotateX(const MotionRun& run, const ColorState state);
        /// @bechaml setter
        void RotateY(const MotionRun& run);
        /// @bechaml setter
        void RotateY(const MotionRun& run, const ColorState state);
        /// @bechaml setter
        void RotateZ(const MotionRun& run);
        /// @bechaml setter
        void RotateZ(const MotionRun& run, const ColorState state);

        /// @brief Scales the mesh along one axis between two factors of its size, run after run, or while it's in the state
        /// @bechaml setter
        void ScaleX(const MotionRun& run);
        /// @bechaml setter
        void ScaleX(const MotionRun& run, const ColorState state);
        /// @bechaml setter
        void ScaleY(const MotionRun& run);
        /// @bechaml setter
        void ScaleY(const MotionRun& run, const ColorState state);
        /// @bechaml setter
        void ScaleZ(const MotionRun& run);
        /// @bechaml setter
        void ScaleZ(const MotionRun& run, const ColorState state);

        /// @brief Moves the mesh along one axis between two places, run after run, or while it's in the state. The places are
        ///        its position's, in the model file's units
        /// @bechaml setter
        void MoveX(const MotionRun& run);
        /// @bechaml setter
        void MoveX(const MotionRun& run, const ColorState state);
        /// @bechaml setter
        void MoveY(const MotionRun& run);
        /// @bechaml setter
        void MoveY(const MotionRun& run, const ColorState state);
        /// @bechaml setter
        void MoveZ(const MotionRun& run);
        /// @bechaml setter
        void MoveZ(const MotionRun& run, const ColorState state);

        /// @brief Holds the mesh's motions where they are, and resumes them from there
        /// @bechaml slot
        void StopMotions();
        /// @bechaml slot
        void StartMotions();

        /// @brief Holds the mesh's motions from the start, as if StopMotions ran once they were set; false resumes them
        void SetMotionsStopped(const bool stopped);

        /// @brief Returns whether the mesh's motions are held
        bool AreMotionsStopped() const;

        /// @brief Adds a flavor after the ones added before, as IWidget::AddFlavor does. The mesh takes its motions from it
        void AddFlavor(std::string_view name);

        /// @brief Returns the flavors added, in their order
        const std::vector<std::string>& GetFlavors() const;

        /// @brief Returns the lines along the edges of the mesh's polygons, hidden until GetWireframe().Show(true). Shown, they
        ///        are drawn on this mesh instead of the model's, and follow the mesh's own state
        Wireframe& GetWireframe();
        const Wireframe& GetWireframe() const;

        /// @brief Sets what the model draws of this mesh, over the model's own mask (Model::SetDrawMask). its texture, its color
        ///        (SetColor) or both, and its wireframe. ModelDrawMask::Wireframe shows the mesh's own wireframe
        ///        (GetWireframe().Show(true)). Without it, neither the mesh's nor the model's wireframe covers the mesh
        void SetDrawMask(const ModelDrawMask mask);

        /// @brief Returns what the model draws of this mesh, nothing while it draws the mesh as its own mask says
        std::optional<ModelDrawMask> GetDrawMask() const;

        /// @brief Has the model draw this mesh as its own mask says again (default)
        void FollowModelDrawMask();

        /// @brief Sets the color ModelDrawMask::Color paints this mesh in, over the model's (Model::SetColor)
        void SetColor(const glm::vec4& color);

        /// @brief Returns the color set on this mesh, nothing while it takes the model's
        const std::optional<glm::vec4>& GetColor() const;

        /// @brief Has this mesh take the model's color again (default)
        void FollowModelColor();

    private:
        friend class Model; //draws, places and hovers it
        friend class ModelMeshReference; //tells whether it's gone

        /// @brief Where the mesh lies now within the model, in the model file's units: placed by its position, rotation and
        ///        size, with its motions on top, turned and scaled around its center
        glm::mat4 getPlacement() const;

        /// @brief Takes its flavors' motions again when a flavor changed since it last took them
        void followFlavors();

        /// @brief Hovers and clicks the mesh as a Button is, from where the model found the pointer this frame
        void interact(const bool isUnderPointer, const bool isPressed);

        /// @brief Starts the motions of the state and shows the wireframe's colors of it
        void setColors(const ColorState state);

        std::string _name {};
        glm::vec3
            _center { 0.0f },
            _position { 0.0f },
            _rotation { 0.0f },
            _size { 1.0f };
        bool _isShown { true };
        Motions _motions {};
        std::vector<std::string> _flavorNames {};
        u32 _styleGeneration { 0 }; //the StylingManager's generation the flavors' motions were last taken at
        Wireframe _wireframe {};
        std::optional<ModelDrawMask> _drawMask {}; //the texture and color bits; the wireframe's own Shown holds the Wireframe bit
        std::optional<glm::vec4> _color {};
        std::shared_ptr<const bool> _lifetimeToken { std::make_shared<const bool>(true) }; //expires with the mesh, for ModelMeshReference
    };

    /// @brief Borrows a Model's mesh and tells whether it is gone, as WidgetReference does a widget. Once the model loads another
    ///        file or goes, the reference is empty
    class ModelMeshReference
    {
    public:
        ModelMeshReference() = default;
        ModelMeshReference(std::nullptr_t) {}

        /// @brief Refers to the mesh, or to nothing when it is nullptr
        ModelMeshReference(ModelMesh* mesh);

        /// @brief Returns the mesh, or nullptr once it is gone
        ModelMesh* Get() const;
        ModelMesh* operator->() const;
        ModelMesh& operator*() const;

        /// @brief Whether the mesh still exists
        explicit operator bool() const;

        /// @brief Refers to nothing
        void Reset();

    private:
        ModelMesh* _mesh { nullptr };
        std::weak_ptr<const bool> _lifetime {};
    };
}