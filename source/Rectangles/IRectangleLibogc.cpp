#include "IRectangle.hpp"
#include "GxDraw.hpp"
#include "Math.hpp"
#include <cmath>

void RetroFuturaGUI::IRectangle::drawShape(const f32 borderWidth)
{
    updateShownCornerRadii();
    const f32 seconds { _stepClock.TakeSeconds() };
    const std::span<const glm::vec4> colors { getDrawnColors() };
    advanceGradient(seconds);

    if(colors.empty())
        return;

    Matrix4 skew {};
    skew.GetMtx()[0][1] = std::tan(Math::DegreesToRadians(_skew)); //x moves by the height, as in Quad.vs
    GxDraw::DrawShape
    (
        _projection.GetProjectionMatrix(),
        Matrix4(Shader::GetDrawFrame()) * _translationMatrix * _rotationMatrix * skew,
        _scale,
        GxDraw::Outline { ._CornerRadii = _shownCornerRadii, ._CutCorners = _cutCorners, ._BorderWidth = borderWidth },
        GxDraw::Fill { ._Type = _fillType, ._Colors = colors, ._Offset = _gradientOffset, ._Degree = _gradientDegree }
    );
}

//GX takes the quad's corners with every draw, so there is no shared one to make
void RetroFuturaGUI::IRectangle::createQuad()
{
}

void RetroFuturaGUI::IRectangle::deleteQuad()
{
}