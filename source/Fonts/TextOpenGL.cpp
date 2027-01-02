#include "Text.hpp"
#include "Math.hpp"
#include "ShaderManager.hpp"
#include <algorithm>

RetroFuturaGUI::Text::~Text()
{
    glDeleteBuffers(1, &_mesh._Vbo);
    glDeleteBuffers(1, &_outlineMesh._Vbo);
    glDeleteBuffers(1, &_shadowMesh._Vbo);
    glDeleteBuffers(1, &_glowMesh._Vbo);
    glDeleteBuffers(1, &_innerGlowMesh._Vbo);
    glDeleteBuffers(1, &_shadowFade._Mesh._Vbo);
    glDeleteBuffers(1, &_glowFade._Mesh._Vbo);
    glDeleteBuffers(1, &_innerGlowFade._Mesh._Vbo);
}

void RetroFuturaGUI::Text::initMesh(GlyphMesh* mesh)
{
    glGenBuffers(1, &mesh->_Vbo);
    mesh->_VertexArray = std::make_unique<VertexArray>([vbo = mesh->_Vbo]()
    {
        constexpr GLsizei stride { static_cast<GLsizei>(GlyphMesh::_FloatsPerVertex * sizeof(f32)) };
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, nullptr); // position
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)(2 * sizeof(f32))); // uv
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, stride, (void*)(4 * sizeof(f32))); // the line's middle
        glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, stride, (void*)(5 * sizeof(f32))); // the cluster's middle
        glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, stride, (void*)(7 * sizeof(f32))); // the cluster's index
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
        glEnableVertexAttribArray(3);
        glEnableVertexAttribArray(4);
    });
}

void RetroFuturaGUI::Text::drawLayers()
{
    //The text's layers lie a hair apart, closer than the depth buffer tells apart once the text is tilted, so they draw in
    //order without writing depth. The glyphs and the outline write it afterwards, so what is drawn later still meets them
    GLboolean writesDepth { GL_TRUE };
    glGetBooleanv(GL_DEPTH_WRITEMASK, &writesDepth);
    glDepthMask(GL_FALSE);

    drawShadow();
    drawGlow();
    drawOutline();
    drawGlyphs();
    drawInnerGlow();

    glDepthMask(writesDepth);

    if(GL_TRUE == writesDepth)
        writeDepth();
}

void RetroFuturaGUI::Text::drawGlyphs()
{
    if(_mesh._Draws.empty())
        return;

    Shader& shader { ShaderManager::GetTextShader(_fillType) };
    uploadPlacement(shader, _translationMatrix);
    uploadFill(shader, getFogFeatures());

    if(0 != getFogFeatures())
        uploadFog(shader);

    uploadImage(shader, Vector2::Maximum(_textSpan, Vector2(1.0f)));
    shader.SetUniformVec4("uPulsePeakColor", _glyphPulse.GetPeakColor());
    drawMesh(shader, &_mesh);
}

void RetroFuturaGUI::Text::writeDepth()
{
    //The programs keep the fills just uploaded, so each discards where its glyphs don't cover
    GLboolean colorMask[4] { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };
    glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);

    if(0.0f < _outlineWidth && !_outlineMesh._Draws.empty())
    {
        Shader& outlineShader { ShaderManager::GetTextShader(_outline._fillType) };
        uploadPlacement(outlineShader, _translationMatrix * Matrix4::Translation(Vector3(0.0f, 0.0f, -_outlineDepthOffset)));
        drawMesh(outlineShader, &_outlineMesh);
    }

    if(!_mesh._Draws.empty())
    {
        Shader& shader { ShaderManager::GetTextShader(_fillType) };
        uploadPlacement(shader, _translationMatrix);
        drawMesh(shader, &_mesh);
    }

    glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);
}

void RetroFuturaGUI::Text::drawOutline()
{
    if(0.0f >= _outlineWidth || _outlineMesh._Draws.empty())
        return;

    //Follows the text's transitions, whichever the widget gave it; a little further back than the glyphs.
    _outline.SetTransitionSettings(_transitionSettings);
    Shader& shader { ShaderManager::GetTextShader(_outline._fillType) };
    uploadPlacement(shader, _translationMatrix * Matrix4::Translation(Vector3(0.0f, 0.0f, -_outlineDepthOffset)));
    _outline.uploadFill(shader, 0);
    _outline.uploadImage(shader, Vector2::Maximum(_textSpan, Vector2(1.0f)));
    drawMesh(shader, &_outlineMesh);
}

void RetroFuturaGUI::Text::drawShadow()
{
    if(!_hasShadowMesh || _shadowMesh._Draws.empty())
        return;

    //Scaled around the middle of the text's span, then moved. Behind the outline, which draws next
    const Vector3 center { _textSpan._X * 0.5f, (TextFlow::Horizontal == _textFlow ? _ascender : 0.0f) - _textSpan._Y * 0.5f, 0.0f };
    const f32 scale { _dropShadow.getShownScale() }; //moved and scaled as drawn, so these follow the transition. The blur is in the glyphs
    const Matrix4 placement
    {
        _translationMatrix * Matrix4::Translation(Vector3(_dropShadow.getShownOffset(), -_shadowDepthOffset))
        * Matrix4::Translation(center)
        * Matrix4::Scaling(Vector3(scale, scale, 1.0f))
        * Matrix4::Translation(-center)
    };

    _dropShadow.SetTransitionSettings(_transitionSettings);
    Shader& shader { ShaderManager::GetTextShader(_dropShadow._fillType) };
    uploadPlacement(shader, placement);
    _dropShadow.uploadFill(shader, 0);
    _dropShadow.uploadImage(shader, Vector2::Maximum(_textSpan, Vector2(1.0f)));
    drawFading(shader, &_shadowMesh, &_shadowFade, _dropShadow.getGlyphProgress());
}

void RetroFuturaGUI::Text::drawGlow()
{
    if(!_hasGlowMesh || _glowMesh._Draws.empty())
        return;

    if(!_glow.isDrawn()) //its glyphs are built ahead for a flash still to come
        return;

    _glow.SetTransitionSettings(_transitionSettings);
    Shader& shader { ShaderManager::GetTextShader(_glow._fillType) };
    uploadPlacement(shader, _translationMatrix * Matrix4::Translation(Vector3(0.0f, 0.0f, -_glowDepthOffset)));
    _glow.uploadFill(shader, 0);
    _glow.uploadImage(shader, Vector2::Maximum(_textSpan, Vector2(1.0f)));
    shader.SetUniformFloat("uPulseGlow", _glyphPulse.GetGlowAmount());
    drawFading(shader, &_glowMesh, &_glowFade, _glow.getGlyphProgress());
}

void RetroFuturaGUI::Text::drawInnerGlow()
{
    if(!_hasInnerGlowMesh || _innerGlowMesh._Draws.empty())
        return;

    if(!_innerGlow.isDrawn()) //its glyphs are built ahead for a flash still to come
        return;

    _innerGlow.SetTransitionSettings(_transitionSettings);
    Shader& shader { ShaderManager::GetTextShader(_innerGlow._fillType) };
    uploadPlacement(shader, _translationMatrix * Matrix4::Translation(Vector3(0.0f, 0.0f, _innerGlowDepthOffset)));
    _innerGlow.uploadFill(shader, 0);
    _innerGlow.uploadImage(shader, Vector2::Maximum(_textSpan, Vector2(1.0f)));
    shader.SetUniformFloat("uPulseGlow", _glyphPulse.GetGlowAmount());
    drawFading(shader, &_innerGlowMesh, &_innerGlowFade, _innerGlow.getGlyphProgress());
}

void RetroFuturaGUI::Text::drawFading(Shader& shader, GlyphMesh* mesh, EffectFade* fade, const f32 progress)
{
    if(!fade)
        return;

    if(1.0f <= progress)
        fade->_IsShown = false;

    if(!fade->_IsShown)
    {
        drawMesh(shader, mesh);
        return;
    }

    fade->_Progress = progress;

    //The program again in each scope, which uploads the opacity
    {
        Shader::OpacityScope fadingOut { 1.0f - progress };
        shader.UseProgram();
        drawMesh(shader, &fade->_Mesh);
    }

    Shader::OpacityScope fadingIn { progress };
    shader.UseProgram();
    drawMesh(shader, mesh);
}

void RetroFuturaGUI::Text::uploadPlacement(Shader& shader, const Matrix4& translation) const
{
    shader.UseProgram();
    shader.SetUniformMat4("uProjection", _projection.GetProjectionMatrix());
    shader.SetUniformMat4("uPosition", translation);
    shader.SetUniformMat4("uRotation", _rotationMatrix);
    shader.SetUniformMat4("uScaling", Matrix4());
    shader.SetUniformInt("uGlyphs", 0);
    shader.SetUniformFloat("uColorGlyphTint", _colorGlyphTint);

    //Glyphs are cut at the parent's edges by the shader, in the text's own space, so moving or scrolling the text doesn't
    //build its mesh again.
    const Vector4 clipBox { getClipBox() };
    shader.SetUniformVec4("uTextClip", Vector4(clipBox.GetXY() - _positionAligned, clipBox.GetZW() - _positionAligned));

    //The fill, the raster and the fog run across the whole span, whose top is the font's ascender above the first baseline, or for columns the placed position itself
    shader.SetUniformVec2("uScale", Vector2::Maximum(_textSpan, Vector2(1.0f)));
    shader.SetUniformVec2("uSpanCenter", Vector2(_textSpan._X * 0.5f, (TextFlow::Horizontal == _textFlow ? _ascender : 0.0f) - _textSpan._Y * 0.5f));

    //A mask per line spans a line from its lowest to its highest glyph, or a column's width
    const bool isVertical { TextFlow::Horizontal != _textFlow };
    shader.SetUniformInt("uMaskPerLine", MaskSpan::EachLine == _maskSpan ? 1 : 0);
    shader.SetUniformInt("uIsVertical", isVertical ? 1 : 0);
    shader.SetUniformFloat("uLineExtent", std::max(isVertical ? _lineHeight : _ascender + _descender, 1.0f));
    uploadGlyphJitter(shader);
    uploadGlyphPulse(shader);
}

void RetroFuturaGUI::Text::uploadGlyphPulse(Shader& shader) const
{
    shader.SetUniformInt("uPulseCount", static_cast<i32>(_pulseValueCount));

    if(0 == _pulseValueCount)
        return;

    shader.SetUniformFloat("uPulseValues", _pulseValues.data(), static_cast<u32>(_pulseValueCount));
    shader.SetUniformFloat("uPulseLastCluster", _pulseLastCluster);
    shader.SetUniformFloat("uPulseScale", _glyphPulse.GetScaleAmount());
    shader.SetUniformFloat("uPulseTurn", Math::DegreesToRadians(_glyphPulse.GetRotateAmount()));
    shader.SetUniformVec4("uPulsePeakColor", Vector4(0.0f));
    shader.SetUniformFloat("uPulseGlow", 0.0f);
}

void RetroFuturaGUI::Text::uploadGlyphJitter(Shader& shader) const
{
    const bool isShown { isJittering(_jitterFrom) || isJittering(_jitterTo) };
    shader.SetUniformInt("uGlyphJitter", isShown ? 1 : 0);

    if(!isShown)
        return;

    shader.SetUniformVec4("uJitterFromRanges", getJitterRanges(_jitterFrom));
    shader.SetUniformVec2("uJitterFromTurn", getJitterTurn(_jitterFrom));
    shader.SetUniformVec4("uJitterToRanges", getJitterRanges(_jitterTo));
    shader.SetUniformVec2("uJitterToTurn", getJitterTurn(_jitterTo));
    shader.SetUniformInt("uJitterFromPose", static_cast<i32>(_jitterFromPose));
    shader.SetUniformInt("uJitterToPose", static_cast<i32>(_jitterPose));
    shader.SetUniformInt("uJitterSeed", static_cast<i32>(_jitterSeed));
    shader.SetUniformFloat("uJitterProgress", _jitterProgress);
}

void RetroFuturaGUI::Text::drawMesh(Shader& shader, GlyphMesh* mesh)
{
    if(!mesh)
        return;

    if(!mesh->_VertexArray)
        initMesh(mesh); //an outline's or effect's mesh, the first time it is drawn

    if(!mesh->_VertexArray)
        return;

    mesh->_VertexArray->Bind();

    if(mesh->_IsChanged)
    {
        glBindBuffer(GL_ARRAY_BUFFER, mesh->_Vbo);
        glBufferData(GL_ARRAY_BUFFER, mesh->_Vertices.size() * sizeof(f32), mesh->_Vertices.data(), GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        mesh->_IsChanged = false;
    }

    glActiveTexture(GL_TEXTURE0);

    //Glyphs may overlap at the same depth, like the children a font lays over the parents in 👩‍👩‍👧‍👦. GL_LEQUAL lets a later one draw over an earlier one
    GLint depthFunction { GL_LESS };
    glGetIntegerv(GL_DEPTH_FUNC, &depthFunction);
    glDepthFunc(GL_LEQUAL);

    for (const GlyphDraw& draw : mesh->_Draws)
    {
        shader.SetUniformInt("uColorGlyphs", draw._IsColor ? 1 : 0);
        glBindTexture(GL_TEXTURE_2D, draw._TextureID);
        glDrawArrays(GL_TRIANGLES, draw._VertexStart, draw._VertexCount);
    }

    glDepthFunc(static_cast<GLenum>(depthFunction));
    VertexArray::Unbind();
    glBindTexture(GL_TEXTURE_2D, 0);
}
