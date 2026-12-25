#pragma once
#include "IncludeHelper.hpp"
#include "Projection.hpp"

namespace RetroFuturaGUI
{
    class Table;

    class ITableWidget
    {
    public:
        ITableWidget(Table* parentTable, Projection* projection);
        ITableWidget() = delete;
        virtual ~ITableWidget() = default;

        virtual void Draw() = 0;

        /// @brief Sets the size of the table widget
        virtual void SetSize(const Vector3& size);

        /// @brief Sets the world position of the table widget
        virtual void SetPosition(const Vector3& position);

        /// @brief Sets the rotation of the table widget
        virtual void SetRotation(const Vector3& rotation);

        /// @brief Returns the widget's own size, which can be smaller than the cell holding it
        Vector3 GetSize() const;

        /// @brief Returns the widget's own world position
        Vector3 GetPosition() const;

        /// @brief Returns the widget's own rotation
        Vector3 GetRotation() const;

        enum class TableWidgetTypeID : u32
        {
            None,
            TableText,
            TableColor,
            TableCheckBox,
            TableImage
        };

    protected:
    //Identity
        Table* _parentTable { nullptr };
        TableWidgetTypeID _tableWidgetID { TableWidgetTypeID::None };

    //Geometry
        Projection* _projection { nullptr };
        Vector3
            _position { 0.0f },
            _size { 0.0f },
            _rotation { 0.0f };

    //Logic
        bool isPointInside(const Vector2& point) const;
        bool isPointInsideRect(const Vector2& point, const Vector3& size, const Vector3& position, const Vector3& rotation) const;
    };
}