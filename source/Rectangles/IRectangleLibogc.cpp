#include "IRectangle.hpp"
#include "GxDraw.hpp"
#include "GxGaps.hpp"
#include "Math.hpp"
#include <cmath>

void RetroFuturaGUI::IRectangle::drawShape(const Vector2& size, const f32 borderWidth, const GxFade& fade, const GxFill& fill, const GxGaps& gaps)
{
    updateShownCornerRadii();
    Matrix4 skew {};
    skew.GetMtx()[0][1] = std::tan(Math::DegreesToRadians(_skew)); //x moves by the height as in Quad.vs
    GxDraw::DrawShape
    (
        _projection.GetProjectionMatrix(),
        Matrix4(Shader::GetDrawFrame()) * _translationMatrix * _rotationMatrix * skew,
        size,
        GxDraw::Outline
        { 
            ._CornerRadii = _shownCornerRadii, 
            ._CutCorners = _cutCorners, 
            ._BorderWidth = borderWidth, 
            ._Fade = fade, 
            ._Gaps = gaps 
        },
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