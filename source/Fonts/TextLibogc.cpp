#include "Text.hpp"
#include "GxDraw.hpp"
#include "Math.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

RetroFuturaGUI::Text::~Text()
{
}

void RetroFuturaGUI::Text::initMesh(GlyphMesh*)
{
    //GX takes the vertices with every draw, so a mesh needs no buffer
}

void RetroFuturaGUI::Text::drawLayers()
{
    drawShadow();
    drawGlow();
    drawOutline();
    drawGlyphs();
    drawInnerGlow();

    //The layers lie closer than the depth tells apart, so they draw without writing it. Glyphs alone have written theirs
    if(hasEffects())
        writeDepth();
}

void RetroFuturaGUI::Text::drawShadow()
{
    if(!_hasShadowMesh || _shadowMesh._Draws.empty())
        return;

    //Scaled around the middle of the text's span, then moved. Behind the outline, which draws next
    const Vector3 center { _textSpan._X * 0.5f, (TextFlow::Horizontal == _textFlow ? _ascender : 0.0f) - _textSpan._Y * 0.5f, 0.0f };
    const f32 scale { _dropShadow.getShownScale() };
    const Matrix4 placement
    {
        _translationMatrix * Matrix4::Translation(Vector3(_dropShadow.getShownOffset(), -_shadowDepthOffset))
        * Matrix4::Translation(center)
        * Matrix4::Scaling(Vector3(scale, scale, 1.0f))
        * Matrix4::Translation(-center)
    };
    _dropShadow.SetTransitionSettings(_transitionSettings);
    drawFading(_dropShadow.makeFill(getFillSize()), _shadowMesh, &_shadowFade, _dropShadow.getGlyphProgress(), placement);
}

void RetroFuturaGUI::Text::drawGlow()
{
    if(!_hasGlowMesh || _glowMesh._Draws.empty())
        return;

    if(!_glow.isDrawn()) //its glyphs are built ahead for a flash still to come
        return;

    _glow.SetTransitionSettings(_transitionSettings);
    GxFill fill { _glow.makeFill(getFillSize()) };
    fill._Pulse._GlowAmount = 0 == _pulseValueCount ? 0.0f : _glyphPulse.GetGlowAmount();
    drawFading(fill, _glowMesh, &_glowFade, _glow.getGlyphProgress(), _translationMatrix * Matrix4::Translation(Vector3(0.0f, 0.0f, -_glowDepthOffset)));
}

void RetroFuturaGUI::Text::drawOutline()
{
    if(0.0f >= _outlineWidth || _outlineMesh._Draws.empty())
        return;

    _outline.SetTransitionSettings(_transitionSettings);
    drawMesh(_outline.makeFill(getFillSize()), _outlineMesh, _translationMatrix * Matrix4::Translation(Vector3(0.0f, 0.0f, -_outlineDepthOffset)), false);
}

void RetroFuturaGUI::Text::drawGlyphs()
{
    if(_mesh._Draws.empty())
        return;

    GxFill fill { makeFill(getFillSize()) };
    fill._Fog = makeFog();

    if(0 != _pulseValueCount)
        fill._Pulse._PeakColor = _glyphPulse.GetPeakColor();

    drawMesh(fill, _mesh, _translationMatrix, !hasEffects());
}

void RetroFuturaGUI::Text::drawInnerGlow()
{
    if(!_hasInnerGlowMesh || _innerGlowMesh._Draws.empty())
        return;

    if(!_innerGlow.isDrawn()) //its glyphs are built ahead for a flash still to come
        return;

    _innerGlow.SetTransitionSettings(_transitionSettings);
    GxFill fill { _innerGlow.makeFill(getFillSize()) };
    fill._Pulse._GlowAmount = 0 == _pulseValueCount ? 0.0f : _glyphPulse.GetGlowAmount();
    drawFading(fill, _innerGlowMesh, &_innerGlowFade, _innerGlow.getGlyphProgress(), _translationMatrix * Matrix4::Translation(Vector3(0.0f, 0.0f, _innerGlowDepthOffset)));
}

void RetroFuturaGUI::Text::writeDepth()
{
    if(0.0f < _outlineWidth)
        drawMeshDepth(_outlineMesh, _translationMatrix * Matrix4::Translation(Vector3(0.0f, 0.0f, -_outlineDepthOffset)));

    drawMeshDepth(_mesh, _translationMatrix);
}

void RetroFuturaGUI::Text::drawFading(const GxFill& fill, const GlyphMesh& mesh, EffectFade* fade, const f32 progress, const Matrix4& translation) const
{
    if(!fade)
        return;

    if(1.0f <= progress)
        fade->_IsShown = false;

    if(!fade->_IsShown)
    {
        drawMesh(fill, mesh, translation, false);
        return;
    }

    fade->_Progress = progress;

    {
        Shader::OpacityScope fadingOut { 1.0f - progress };
        drawMesh(fill, fade->_Mesh, translation, false);
    }

    Shader::OpacityScope fadingIn { progress };
    drawMesh(fill, mesh, translation, false);
}

void RetroFuturaGUI::Text::drawMesh(const GxFill& fill, const GlyphMesh& mesh, const Matrix4& translation, const bool writesDepth) const
{
    drawPages(fill, mesh, translation, static_cast<u32>(writesDepth ? GxDraw::GlyphPass::ColorAndDepth : GxDraw::GlyphPass::Color));
}

void RetroFuturaGUI::Text::drawMeshDepth(const GlyphMesh& mesh, const Matrix4& translation) const
{
    drawPages(GxFill { ._Colors = { &_defaultColor, 1 } }, mesh, translation, static_cast<u32>(GxDraw::GlyphPass::Depth));
}

void RetroFuturaGUI::Text::drawPages(const GxFill& fill, const GlyphMesh& mesh, const Matrix4& translation, const u32 pass) const
{
    const Matrix4
        projection { _projection.GetProjectionMatrix() },
        placement { Matrix4(Shader::GetDrawFrame()) * translation * _rotationMatrix };
    const Vector4 clipBox { getClipBox() };
    const Vector2
        lowest { clipBox.GetXY() - _positionAligned },
        highest { clipBox.GetZW() - _positionAligned };
    const bool
        isVertical { TextFlow::Horizontal != _textFlow },
        isJittered { isJittering(_jitterFrom) || isJittering(_jitterTo) },
        isPulsing { 0 != _pulseValueCount };

    //The span's top is the font's ascender above the first baseline, or for columns the placed position itself
    const GxDraw::GlyphArea area
    {
        ._Size = getFillSize(),
        ._Middle = Vector2(_textSpan._X * 0.5f, (isVertical ? 0.0f : _ascender) - _textSpan._Y * 0.5f),
        ._HasMaskPlaces = 0 != fill._Mask._Texture && MaskSpan::EachLine == _maskSpan,
        ._AreGlyphsMoved = isJittered || isPulsing
    };
    const f32 lineExtent { std::max(isVertical ? _lineHeight : _ascender + _descender, 1.0f) };

    f32
        blend { 0.0f }, //of the glyph in hand, from its pulse value
        brightness { 1.0f };

    const auto makeVertex = [&](const Vector2& position, const Vector2& pagePlace, const f32 lineCenter)
    {
        GxDraw::GlyphVertex vertex { ._Position = position, ._PagePlace = pagePlace, ._MaskPosition = position - area._Middle, ._Blend = blend, ._Brightness = brightness };

        if(!area._HasMaskPlaces)
            return vertex;

        //Per line, the mask spans the line across it and the whole text along it
        if(isVertical)
            vertex._MaskPosition._X = (position._X - lineCenter) / lineExtent * area._Size._X;
        else
            vertex._MaskPosition._Y = (position._Y - lineCenter) / lineExtent * area._Size._Y;

        return vertex;
    };

    static std::vector<GxDraw::GlyphVertex> vertices {}; //kept between draws to save the allocations

    for(const GlyphDraw& draw : mesh._Draws)
    {
        vertices.clear();
        vertices.reserve(static_cast<uSize>(draw._VertexCount));

        //appendGlyphQuad lays each glyph as six corners: the first at its left bottom, the third at its right top
        for(i32 vertex { draw._VertexStart }; vertex < draw._VertexStart + draw._VertexCount; vertex += 6)
        {
            const f32
                * leftBottom { &mesh._Vertices[static_cast<uSize>(vertex) * GlyphMesh::_FloatsPerVertex] },
                * rightTop { leftBottom + 2 * GlyphMesh::_FloatsPerVertex };
            const f32 lineCenter { leftBottom[4] };
            const u32 cluster { static_cast<u32>(leftBottom[7] + 0.5f) };
            const f32
                pulse { getPulseValue(cluster) },
                amount { std::clamp(pulse, 0.0f, 1.0f) };
            blend = amount * fill._Pulse._PeakColor._A;
            brightness = std::lerp(1.0f, amount, fill._Pulse._GlowAmount);

            //Around the glyph, then again after a cut, which adds a corner at each edge at most
            std::array<GxDraw::GlyphVertex, 8>
                corners
                {
                    makeVertex(Vector2(leftBottom[0], leftBottom[1]), Vector2(leftBottom[2], leftBottom[3]), lineCenter),
                    makeVertex(Vector2(leftBottom[0], rightTop[1]), Vector2(leftBottom[2], rightTop[3]), lineCenter),
                    makeVertex(Vector2(rightTop[0], rightTop[1]), Vector2(rightTop[2], rightTop[3]), lineCenter),
                    makeVertex(Vector2(rightTop[0], leftBottom[1]), Vector2(rightTop[2], leftBottom[3]), lineCenter)
                },
                cut {};
            uSize cornerCount { 4 };

            if(isJittered || isPulsing)
            {
                const JitterPose pose { pulsePose(isJittered ? getJitterPose(cluster) : JitterPose {}, pulse) };
                const Vector2 middle { leftBottom[5], leftBottom[6] };
                const f32
                    cosine { std::cos(pose._Angle) },
                    sine { std::sin(pose._Angle) };

                for(uSize corner { 0 }; corner < cornerCount; ++corner)
                {
                    const Vector2 local { (corners[corner]._Position - middle) * pose._Scale };
                    corners[corner] = makeVertex(middle + Vector2(cosine * local._X - sine * local._Y, sine * local._X + cosine * local._Y) + pose._Offset, corners[corner]._PagePlace, lineCenter);
                }
            }

            //Cut at the parent's four edges, one after the other. A glyph cut at an edge shows that much less of its page
            for(uSize edge { 0 }; edge < 4; ++edge)
            {
                const auto getInside = [&](const Vector2& position)
                {
                    switch(edge)
                    {
                        case 0: return position._X - lowest._X;
                        case 1: return position._Y - lowest._Y;
                        case 2: return highest._X - position._X;
                        default: return highest._Y - position._Y;
                    }
                };

                if(std::all_of(corners.begin(), corners.begin() + cornerCount, [&](const GxDraw::GlyphVertex& corner) { return 0.0f <= getInside(corner._Position); }))
                    continue;

                uSize cutCount { 0 };

                for(uSize corner { 0 }; corner < cornerCount && cut.size() > cutCount; ++corner)
                {
                    const GxDraw::GlyphVertex
                        & from { corners[corner] },
                        & to { corners[(corner + 1) % cornerCount] };
                    const f32
                        fromInside { getInside(from._Position) },
                        toInside { getInside(to._Position) };

                    if(0.0f <= fromInside)
                        cut[cutCount++] = from;

                    if((0.0f <= fromInside) == (0.0f <= toInside) || cut.size() <= cutCount)
                        continue;

                    const f32 amount { fromInside / (fromInside - toInside) };
                    cut[cutCount++] = makeVertex(from._Position + (to._Position - from._Position) * amount, from._PagePlace + (to._PagePlace - from._PagePlace) * amount, lineCenter);
                }

                corners = cut;
                cornerCount = cutCount;

                if(3 > cornerCount)
                    break; //wholly outside
            }

            for(uSize corner { 1 }; corner + 1 < cornerCount; ++corner)
                vertices.insert(vertices.end(), { corners[0], corners[corner], corners[corner + 1] });
        }

        GxDraw::DrawGlyphs(projection, placement, area, fill, draw._TextureID, vertices, static_cast<GxDraw::GlyphPass>(pass));
    }
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Text::getFillSize() const
{
    return Vector2::Maximum(_textSpan, Vector2(1.0f));
}

bool RetroFuturaGUI::Text::hasEffects() const
{
    return (_hasShadowMesh && !_shadowMesh._Draws.empty()) || (_hasGlowMesh && !_glowMesh._Draws.empty()) || (0.0f < _outlineWidth && !_outlineMesh._Draws.empty()) || (_hasInnerGlowMesh && !_innerGlowMesh._Draws.empty());
}

RetroFuturaGUI::Text::JitterPose RetroFuturaGUI::Text::getJitterPose(const u32 cluster) const
{
    const JitterPose
        from { getJitterPose(cluster, _jitterFromPose, _jitterFrom) },
        to { getJitterPose(cluster, _jitterPose, _jitterTo) };
    return JitterPose
    {
        ._Offset = from._Offset + (to._Offset - from._Offset) * _jitterProgress,
        ._Scale = from._Scale + (to._Scale - from._Scale) * _jitterProgress,
        ._Angle = std::lerp(from._Angle, to._Angle, _jitterProgress)
    };
}

RetroFuturaGUI::Text::JitterPose RetroFuturaGUI::Text::getJitterPose(const u32 cluster, const u32 number, const GlyphJitter& jitter) const
{
    const Vector4 ranges { getJitterRanges(jitter) };
    const Vector2 turn { getJitterTurn(jitter) };
    const u32 key { hashJitter(cluster ^ hashJitter(number ^ hashJitter(_jitterSeed))) };
    const f32
        scaleX { getJitterRandom(key, 2) },
        scaleY { 0.5f < turn._Y ? getJitterRandom(key, 3) : scaleX }; //one factor keeps the glyph's shape
    return JitterPose
    {
        ._Offset = Vector2(getJitterRandom(key, 0), getJitterRandom(key, 1)) * ranges.GetXY(),
        ._Scale = Vector2(1.0f) + Vector2(scaleX, scaleY) * ranges.GetZW(),
        ._Angle = getJitterRandom(key, 4) * turn._X
    };
}

f32 RetroFuturaGUI::Text::getPulseValue(const u32 cluster) const
{
    if(0 == _pulseValueCount)
        return 0.0f;

    const f32 place { std::clamp(static_cast<f32>(cluster) / _pulseLastCluster, 0.0f, 1.0f) * static_cast<f32>(_pulseValueCount - 1) };
    const uSize
        first { static_cast<uSize>(place) },
        second { std::min(first + 1, _pulseValueCount - 1) };
    return std::lerp(_pulseValues[first], _pulseValues[second], place - static_cast<f32>(first));
}

RetroFuturaGUI::Text::JitterPose RetroFuturaGUI::Text::pulsePose(const JitterPose& pose, const f32 value) const
{
    //Laid over the jitter's pose around the same middle, so what the jitter moved it by grows and turns along
    const f32
        scale { std::max(1.0f + value * _glyphPulse.GetScaleAmount(), 0.05f) },
        angle { value * Math::DegreesToRadians(_glyphPulse.GetRotateAmount()) },
        cosine { std::cos(angle) },
        sine { std::sin(angle) };
    const Vector2 offset { pose._Offset * scale };
    return JitterPose
    {
        ._Offset = Vector2(cosine * offset._X - sine * offset._Y, sine * offset._X + cosine * offset._Y),
        ._Scale = pose._Scale * scale,
        ._Angle = pose._Angle + angle
    };
}

u32 RetroFuturaGUI::Text::hashJitter(u32 value)
{
    value ^= value >> 16;
    value *= 0x7FEB352Du;
    value ^= value >> 15;
    value *= 0x846CA68Bu;
    value ^= value >> 16;
    return value;
}

f32 RetroFuturaGUI::Text::getJitterRandom(const u32 key, const u32 channel)
{
    return static_cast<f32>(hashJitter(key + channel * 0x9E3779B9u) >> 8) / 8388607.5f - 1.0f;
}