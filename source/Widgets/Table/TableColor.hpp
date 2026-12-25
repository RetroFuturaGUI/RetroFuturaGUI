#pragma once
#include "IncludeHelper.hpp"
#include "ITableWidget.hpp"
#include "Plane.hpp"

namespace RetroFuturaGUI
{
    class TableColor final : public ITableWidget
    {
    public:
        TableColor() = delete;
        TableColor(Table* parentTable, Projection* projection, Plane* rectangle);
        ~TableColor() = default;
        TableColor(const TableColor&) = delete;
        TableColor(TableColor&&) = delete;
        auto operator =(const TableColor&) -> TableColor& = delete;
        auto operator =(TableColor&&) -> TableColor& = delete;
        const Vector4& GetColor() const;
        void SetColor(const Vector4& color);
        void Draw() override;

    private:
        inline static const Vector4 _dummyColor  { 0.5f, 0.0f, 1.0f, 1.0f };
        std::vector<Vector4> _color { _dummyColor };
        Plane* _rectangle { nullptr };
    };
}