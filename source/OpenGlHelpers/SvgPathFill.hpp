#pragma once
#include "IncludeHelper.hpp"
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief Runtime color-effect override for a single named SVG path
    struct SvgPathFill
    {
        FillType _FillType { FillType::Solid };
        std::vector<glm::vec4> _Colors;
        f32
            _GradientDegree { 0.0f },
            _GradientOffset { 0.0f },
            _GradientAnimationSpeed { 0.0f },
            _GradientRotationSpeed { 0.0f };
    };
}