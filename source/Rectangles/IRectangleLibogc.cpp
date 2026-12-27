#include "IRectangle.hpp"
#include "GxDraw.hpp"
#include "Math.hpp"
#include <cmath>

void RetroFuturaGUI::IRectangle::drawShape(const f32 borderWidth, const GxFog& fog)
{
    updateShownCornerRadii();
    GxFill fill { makeFill(_scale) };
    fill._Fog = fog;

    Matrix4 skew {};
    skew.GetMtx()[0][1] = std::tan(Math::DegreesToRadians(_skew)); //x moves by the height, as in Quad.vs
    GxDraw::DrawShape
    (
        _projection.GetProjectionMatrix(),
        Matrix4(Shader::GetDrawFrame()) * _translationMatrix * _rotationMatrix * skew,
        _scale,
        GxDraw::Outline { ._CornerRadii = _shownCornerRadii, ._CutCorners = _cutCorners, ._BorderWidth = borderWidth },
        fill
    );
}

//GX takes the quad's corners with every draw, so there is no shared one to make
void RetroFuturaGUI::IRectangle::createQuad()
{
}

void RetroFuturaGUI::IRectangle::deleteQuad()
{
}