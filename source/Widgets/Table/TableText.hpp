#pragma once
#include "ITableWidget.hpp"
#include "ITableTextProperties.hpp"
#include "ITypedText.hpp"
#include "IncludeHelper.hpp"
#include <memory>

namespace RetroFuturaGUI
{
    class TableText final : public ITableWidget, public ITableTextProperties, public ITypedText
    {
        public:
            TableText(Table* parentTable, Projection* projection);
            TableText() = delete;

            void Draw() override;
            void SetSize(const glm::vec3& size) override;
            void SetPosition(const glm::vec3& position) override;
            void SetRotation(const glm::vec3& rotation) override;
            /// @brief Sets the cell's text verbatim. Does not create a value store; updates one only if it exists.
            void SetText(std::string_view text) override;
            void SetTextColors(std::span<const glm::vec4> colors, const ColorState colorState);

            /// @brief Returns the text colors of the given state, empty when unset. Invalid keeps none of its own and returns the Enabled ones
            std::span<const glm::vec4> GetTextColors(const ColorState colorState) const;

            /// @brief Builds the Text that draws the cell, unless it has one. Draw builds it; editing needs it before.
            void ensureText();

        private:
            void renderValueText(std::string_view text, const bool) override; //Table emits the cell's signals itself
    };
}