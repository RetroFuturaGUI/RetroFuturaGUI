#pragma once
#include "IncludeHelper.hpp"
#include "ITableWidget.hpp"
#include "Plane.hpp"

namespace RetroFuturaGUI
{
    class ITexture;

    /// @brief Draws a texture it doesn't own into a table cell, as large as fits inside the cell (minding padding and aspect ratio).
    ///        A table has one for all its image cells. The texture and position are set to each cell before drawing.
    class TableImage final : public ITableWidget
    {
    public:
        TableImage() = delete;
        TableImage(Table* parentTable, Projection* projection, Plane* rectangle);
        ~TableImage() = default;
        TableImage(const TableImage&) = delete;
        TableImage(TableImage&&) = delete;
        auto operator =(const TableImage&) -> TableImage& = delete;
        auto operator =(TableImage&&) -> TableImage& = delete;

        /// @brief The texture the next Draw shows
        void SetTexture(const ITexture* texture);

        /// @brief Returns the texture the next Draw shows, nullptr for none
        const ITexture* GetTexture() const;

        /// @brief The empty space between the picture and the cell's edges.
        void SetPadding(const f32 padding);

        /// @brief Returns the empty space between the picture and the cell's edges
        f32 GetPadding() const;
        void Draw() override;

    private:
        const ITexture* _texture { nullptr };
        Plane* _rectangle { nullptr };
        f32 _padding { 4.0f };
    };
}