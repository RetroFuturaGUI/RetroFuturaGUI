#pragma once
#include "IWidget.hpp"
#include "IClickable.hpp"
#include "Mesh.hpp"
#include "ModelMesh.hpp"
#include "Shader.hpp"
#include "Wireframe.hpp"
#include <memory>
#include <optional>
#include <vector>

namespace RetroFuturaGUI
{
    class Model final : public IWidget, public IClickable
    {
        public:
            /// @brief Constructs an empty Model widget under the given parent widget/window. Call LoadModel to populate it
            Model(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, GLFWwindow* parentWindow);
            Model(const Model&) = delete;
            Model(Model&&) = delete;
            auto operator =(const Model&) = delete;
            auto operator =(Model&&) = delete;
            ~Model() override = default;

            /// @brief Shows the 3D model file at path, replacing any shown before. ResourceManager imports each file once, and
            ///        every Model showing it borrows the same meshes, each with its own place, size and turn
            /// @bechaml setter
            /// @bechaml name ModelPath
            void LoadModel(std::string_view path);

            /// @brief Returns the lines along the edges of the model's polygons, hidden until GetWireframe().Show(true), with
            ///        the glow around them: GetWireframe().GetGlow(). They are this Model's own, whichever others show its file
            Wireframe& GetWireframe();
            const Wireframe& GetWireframe() const;

            /// @brief Returns the meshes the model's file groups under the name, an OBJ's object or a glTF node, to set them on
            ///        their own. GetMesh("Reel_Left")->RotateZ(...). nullptr when the file has none of that name. It lasts until
            ///        the next LoadModel. A ModelMeshReference tells when it's gone
            /// @bechaml named
            ModelMesh* GetMesh(std::string_view name);

            /// @brief Draws the shown meshes of the loaded model, then the wireframes over them: a mesh's own where it shows one, the model's on the others
            void Draw() override;

        protected:
            /// @brief Sets the size (scale) of the model.
            void applySize(const glm::vec3& size) override;

            /// @brief Sets the world position of the model.
            void applyPosition(const glm::vec3& position) override;

            /// @brief Hovers and clicks the model as a Button is, where the view through the pointer passes through the box
            ///        around one of its shown meshes, so it takes the pointer whichever way it's turned. The mesh whose box the view
            ///        enters first is hovered and clicked too
            void interact() override;

            /// @brief Shows the wireframe's and its glow's colors of the state
            void applyColors(const ColorState state) override;

        private:
            /// @brief Draws a wireframe's glow and lines on the meshes drawn before, which hide what lies behind them: owner's
            ///        meshes, or with nullptr the meshes showing no wireframe of their own
            void drawWireframe(Wireframe& wireframe, const ModelMesh* owner);

            /// @brief Draws the lines of owner's meshes (as drawWireframe picks them) with a wireframe shader, in use with its
            ///        fill uploaded
            void drawWireframeWith(Shader& shader, Wireframe& wireframe, const ModelMesh* owner);

            /// @brief Whether a wireframe drawn for owner covers the mesh: owner's own meshes, or with nullptr the shown meshes
            ///        showing no wireframe of their own
            bool isWireframeOn(const uSize meshIndex, const ModelMesh* owner) const;

            /// @brief The screen pixels one pixel of the layout takes under the projection, times its distance to the eye, in a
            ///        viewport of the given height
            f32 getPixelScale(const f32 viewportHeight) const;

            /// @brief The shown mesh whose box the view through the point of the window enters first, nearest the eye
            std::optional<uSize> findMeshAt(const glm::vec2& windowPoint) const;

            /// @brief How far along the line from start along the direction, from 0 to 1 times it, it enters the box; nothing when
            ///        it passes by
            static std::optional<f32> getLineEntry(const glm::vec3& start, const glm::vec3& direction, const glm::vec3& boxMin, const glm::vec3& boxMax);

            /// @brief The scaling the mesh draws with. The model's size, after its ModelMesh placed it. Only the size without one
            glm::mat4 getMeshScaling(const uSize meshIndex) const;

            /// @brief The ModelMesh the mesh belongs to, or nullptr while GetMesh hasn't asked for it
            ModelMesh* getMeshOwner(const uSize meshIndex) const;

            /// @brief Whether the mesh is drawn: not hidden by its ModelMesh
            bool isMeshShown(const uSize meshIndex) const;

            Wireframe _wireframe {};
            std::vector<Mesh>* _meshes { nullptr };
            std::vector<std::unique_ptr<ModelMesh>> _modelMeshes {}; //the ones GetMesh asked for.
            std::vector<ModelMesh*> _meshOwners {}; //one per mesh, nullptr for a mesh no ModelMesh was asked for.
            glm::mat4
                _translationMatrix { 1.0f },
                _scalingMatrix { 1.0f };
    };
}