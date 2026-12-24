#include "Text.hpp"
#include "GxDraw.hpp"
#include <algorithm>
#include <vector>

RetroFuturaGUI::Text::~Text()
{
}

void RetroFuturaGUI::Text::initMesh(GlyphMesh*)
{
    //GX takes the vertices with every draw, so a mesh needs no buffer
}

//The glyphs in the text's first color so far. The outline, shadow, glows and the glyph jitter are still to come
void RetroFuturaGUI::Text::drawLayers()
{
    if(_mesh._Draws.empty())
        return;

    const std::span<const glm::vec4> colors { getDrawnColors() };

    if(colors.empty())
        return;

    const Matrix4
        projection { _projection.GetProjectionMatrix() },
        placement { Matrix4(Shader::GetDrawFrame()) * _translationMatrix * _rotationMatrix };
    const Vector4 clipBox { getClipBox() };
    const Vector2
        lowest { clipBox.GetXY() - _positionAligned },
        highest { clipBox.GetZW() - _positionAligned };
    std::vector<GxDraw::GlyphVertex> vertices {};

    for(const GlyphDraw& draw : _mesh._Draws)
    {
        vertices.clear();
        vertices.reserve(static_cast<uSize>(draw._VertexCount));

        //appendGlyphQuad lays each glyph as six corners: the first at its left bottom, the third at its right top
        for(i32 vertex { draw._VertexStart }; vertex < draw._VertexStart + draw._VertexCount; vertex += 6)
        {
            const f32
                * leftBottom { &_mesh._Vertices[static_cast<uSize>(vertex) * GlyphMesh::_FloatsPerVertex] },
                * rightTop { leftBottom + 2 * GlyphMesh::_FloatsPerVertex };
            const f32
                left { std::max(leftBottom[0], lowest._X) },
                bottom { std::max(leftBottom[1], lowest._Y) },
                right { std::min(rightTop[0], highest._X) },
                top { std::min(rightTop[1], highest._Y) };

            if(right <= left || top <= bottom)
                continue; //wholly outside the parent's edges

            //A glyph cut at an edge shows that much less of its page
            const f32
                uPerPixel { (rightTop[2] - leftBottom[2]) / (rightTop[0] - leftBottom[0]) },
                vPerPixel { (rightTop[3] - leftBottom[3]) / (rightTop[1] - leftBottom[1]) },
                leftU { leftBottom[2] + (left - leftBottom[0]) * uPerPixel },
                rightU { leftBottom[2] + (right - leftBottom[0]) * uPerPixel },
                bottomV { leftBottom[3] + (bottom - leftBottom[1]) * vPerPixel },
                topV { leftBottom[3] + (top - leftBottom[1]) * vPerPixel };
            const GxDraw::GlyphVertex
                leftBottomCorner { ._X = left, ._Y = bottom, ._U = leftU, ._V = bottomV },
                leftTopCorner { ._X = left, ._Y = top, ._U = leftU, ._V = topV },
                rightTopCorner { ._X = right, ._Y = top, ._U = rightU, ._V = topV },
                rightBottomCorner { ._X = right, ._Y = bottom, ._U = rightU, ._V = bottomV };
            vertices.insert(vertices.end(), { leftBottomCorner, leftTopCorner, rightTopCorner, leftBottomCorner, rightTopCorner, rightBottomCorner });
        }

        GxDraw::DrawGlyphs(projection, placement, colors.front(), draw._TextureID, vertices);
    }
}
