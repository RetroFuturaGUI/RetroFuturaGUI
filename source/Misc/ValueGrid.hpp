#pragma once
#include "IncludeHelper.hpp"
#include <span>

namespace RetroFuturaGUI
{
    /// @brief Values laid out as a grid, row by row with _ColumnCount to a row, such as an audio's frequency history. What a
    ///        Surface3dGraph or a Line3dGraph draws as a grid. It doesn't own the values
    struct ValueGrid
    {
        std::span<const f32> _Values {};
        uSize _ColumnCount { 0 };
    };
}