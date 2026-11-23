#pragma once
#include "IWidget.hpp"
#include "IClickable.hpp"
#include "Mesh.hpp"
#include <vector>

namespace RetroFuturaGUI
{
    class Model final : public IWidget, public IClickable
    {
        public:
            /// @brief Constructs an empty Model widget under the given parent widget/window. Call LoadModel to populate it.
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

            /// @brief Draws all meshes of the loaded model.
            void Draw() override;

        protected:
            /// @brief Sets the size (scale) of the model.
            void applySize(const glm::vec3& size) override;

            /// @brief Sets the world position of the model.
            void applyPosition(const glm::vec3& position) override;

            /// @brief Hovers and clicks the model as a Button is, where the view through the pointer passes through the box
            ///        around one of its meshes, so it takes the pointer whichever way it's turned
            void interact() override;

        private:
            /// @brief Whether the view through the point of the window passes through the box around one of the model's meshes
            bool isOnModel(const glm::vec2& windowPoint) const;

            /// @brief Whether the line from start along the direction, from 0 to 1 times it, passes through the box
            static bool isLineThroughBox(const glm::vec3& start, const glm::vec3& direction, const glm::vec3& boxMin, const glm::vec3& boxMax);

            std::vector<Mesh>* _meshes { nullptr };
            glm::mat4
                _translationMatrix { 1.0f },
                _scalingMatrix { 1.0f };
    };

}