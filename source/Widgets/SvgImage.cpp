#include "SvgImage.hpp"
#include "Surface.hpp"
#include "ResourceManager.hpp"
#include "ShaderManager.hpp"
#include <algorithm>
#include <print>

RetroFuturaGUI::SvgImage::SvgImage(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow, std::string_view SvgImagePath, const SvgDrawMode drawMode)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow), _drawMode(drawMode)
{
    _widgetTypeID = WidgetTypeID::SvgImage;
    _glow.SetTransitionSettings(&_transitionSettings);

    if(SvgDrawMode::Mesh == _drawMode)
    {
        _drawing = ResourceManager::ReadSvgDrawing(SvgImagePath);

        if(!_drawing || 0.0f >= _drawing->_Size._X || 0.0f >= _drawing->_Size._Y)
        {
            _drawing.reset();
            return;
        }

        _drawingAspectRatio = _drawing->_Size._X / _drawing->_Size._Y;
        collectNamedPaths();
        return;
    }

    _svgTexture = ResourceManager::CreateSvgTexture(SvgImagePath, projection);

    if(!_svgTexture)
        return;

    _drawingAspectRatio = _svgTexture->GetAspectRatio();
}

void RetroFuturaGUI::SvgImage::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    FitGeometryToTexture();
}

void RetroFuturaGUI::SvgImage::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);

    if(!_svgTexture)
        return;

    _svgTexture->SetPosition(position);
}

void RetroFuturaGUI::SvgImage::FitGeometryToTexture()
{
    const Vector2 widgetSize { _size._X, _size._Y };
    _quadSize = widgetSize;

    //The size the widget's height gives at the drawing's proportions, and the one its width gives: Fit takes the one that stays
    //inside the widget, Fill the one that covers it. A drawing isn't tiled, so Repeat stretches it
    if(ImageFit::Stretch != _imageFit && ImageFit::Repeat != _imageFit && 0.0f < _drawingAspectRatio)
    {
        const Vector2
            byHeight { widgetSize._Y * _drawingAspectRatio, widgetSize._Y },
            byWidth { widgetSize._X, widgetSize._X / _drawingAspectRatio };
        const bool isHeightInside { byHeight._X <= widgetSize._X };
        _quadSize = (ImageFit::Fit == _imageFit) == isHeightInside ? byHeight : byWidth;
    }

    if(!_svgTexture)
        return;

    _svgTexture->SetSize(_quadSize);
}

void RetroFuturaGUI::SvgImage::SetImageFit(const ImageFit fit)
{
    _imageFit = fit;
    FitGeometryToTexture();
}

RetroFuturaGUI::ImageFit RetroFuturaGUI::SvgImage::GetImageFit() const
{
    return _imageFit;
}

RetroFuturaGUI::SvgDrawMode RetroFuturaGUI::SvgImage::GetDrawMode() const
{
    return _drawMode;
}

void RetroFuturaGUI::SvgImage::Draw()
{
    if(SvgDrawMode::Mesh == _drawMode)
    {
        drawMeshes();
        return;
    }

    if(!_svgTexture)
        return;

    rasterizeAtShownSize();
    _svgTexture->Draw();
}

void RetroFuturaGUI::SvgImage::rasterizeAtShownSize()
{
    if(!_svgTexture)
        return;

    const IntVector2 shownSize { IntVector2::Clamp(IntVector2(_quadSize.GetCeiling()), IntVector2(1), IntVector2(_maxRasterSide)) };

    if(shownSize == _svgTexture->GetResolution())
        return;

    _svgTexture->Rasterize(shownSize);
}

void RetroFuturaGUI::SvgImage::buildMeshesAtShownSize()
{
    if(!_drawing)
        return;

    const f32 shownScale { std::max(_quadSize._X / _drawing->_Size._X, _quadSize._Y / _drawing->_Size._Y) };

    if(0.0f >= shownScale)
        return;

    if(0.0f < _meshScale && shownScale <= _meshScale * _meshRebuildFactor && shownScale * _meshRebuildFactor >= _meshScale)
        return;

    SvgMeshes built { SvgMeshBuilder::Build(*_drawing, shownScale) };
    _meshScale = shownScale;
    _meshes.clear();
    _meshes.reserve(built._Meshes.size());

    for(const std::string& warning : built._Warnings)
        std::println("SvgImage {}: {}", _name, warning);

    for(SvgMeshData& data : built._Meshes)
    {
        Mesh& mesh { _meshes.emplace_back(std::move(data), _drawing->_Size) };
        const auto fill { _meshFills.find(mesh.GetName()) };

        if(_meshFills.end() != fill)
            mesh.SetFill(fill->second);
    }
}

void RetroFuturaGUI::SvgImage::buildGlowAtShownSize()
{
    if(!_drawing)
        return;

    if(!_glow.mayBeDrawn() || 0.0f >= _meshScale)
        return;

    //Wide enough for the width shown on its way to the one set. Built wider than that, it is built again once the width arrived
    const f32 width { std::max(_glow.GetWidth(), _glow.getShownWidth()) };
    const bool isWidthArrived { _glow.GetWidth() == _glow.getShownWidth() };

    if(_meshScale == _glowMeshScale && (width == _glowMeshWidth || (width < _glowMeshWidth && !isWidthArrived)))
        return;

    _glowMeshScale = _meshScale;
    _glowMeshWidth = width;
    _glowMesh.reset();
    std::optional<SvgMeshData> glow { SvgMeshBuilder::BuildGlow(*_drawing, _meshScale, width) };

    if(!glow)
    {
        std::println("SvgImage {}: its glow can't be split into triangles", _name);
        return;
    }

    if(glow->_Indices.empty())
        return;

    _glowMesh.emplace(std::move(*glow), _drawing->_Size);
}

void RetroFuturaGUI::SvgImage::drawMeshes()
{
    buildMeshesAtShownSize();
    buildGlowAtShownSize();

    const Matrix4
        position { Matrix4::Translation(_position) },
        scaling { Matrix4::Scaling(Vector3(_quadSize, 1.0f)) };

    glDisable(GL_DEPTH_TEST);
    drawGlow(position, scaling);

    for(Mesh& mesh : _meshes)
        mesh.Draw(_projection.GetProjectionMatrix(), position, Matrix4(), scaling); //turned by the widget's frame.

    glEnable(GL_DEPTH_TEST);
}

void RetroFuturaGUI::SvgImage::drawGlow(const Matrix4& position, const Matrix4& scaling)
{
    if(!_glowMesh)
        return;

    const f32 width { _glow.getShownWidth() };

    if(!_glow.isDrawn() || 0.0f >= width || 0.0f >= _glowMeshScale)
        return;

    if(_glow.FillStyle::getShownColors().empty())
        return;

    Shader& shader { ShaderManager::GetSvgMeshGlowShader(_glow._fillType) };
    shader.UseProgram();
    _glow.uploadFill(shader, 0);
    shader.SetUniformFloat("uGlowWidth", width / _glowMeshScale); //in the drawing's pixels, as the band's distances are.
    _glowMesh->DrawWith(shader, _projection.GetProjectionMatrix(), position, Matrix4(), scaling); //turned by the widget's frame.
}

void RetroFuturaGUI::SvgImage::SetPathFill(std::string_view name, const SvgPathFill& fill)
{
    if(SvgDrawMode::Mesh == _drawMode)
    {
        setMeshFill(name, fill);
        return;
    }

    if(!_svgTexture)
        return;

    _svgTexture->SetPathFill(name, fill);
}

void RetroFuturaGUI::SvgImage::ClearPathFill(std::string_view name)
{
    if(SvgDrawMode::Mesh == _drawMode)
    {
        setMeshFill(name, std::nullopt);
        return;
    }

    if(!_svgTexture)
        return;

    _svgTexture->ClearPathFill(name);
}

void RetroFuturaGUI::SvgImage::setMeshFill(std::string_view name, const std::optional<SvgPathFill>& fill)
{
    for(const std::string& meshName : meshNamesOf(name))
    {
        if(fill)
            _meshFills.insert_or_assign(meshName, *fill);
        else
            _meshFills.erase(meshName);

        for(Mesh& mesh : _meshes)
        {
            if(meshName != mesh.GetName())
                continue;

            if(fill)
                mesh.SetFill(*fill);
            else
                mesh.ClearFill();
        }
    }
}

std::vector<std::string> RetroFuturaGUI::SvgImage::meshNamesOf(std::string_view name) const
{
    std::vector<std::string> meshNames;

    if(!_drawing || name.empty())
        return meshNames;

    for(const SvgShape& shape : _drawing->_Shapes)
    {
        if(shape._Name.empty())
            continue;

        if(name == shape._Name)
        {
            if(shape._Fill)
                meshNames.push_back(shape._Name);

            if(shape._Stroke)
                meshNames.push_back(shape._Name + "_stroke");
        }
        else if(shape._Stroke && name == shape._Name + "_stroke")
            meshNames.push_back(std::string(name));
    }

    return meshNames;
}

void RetroFuturaGUI::SvgImage::collectNamedPaths()
{
    if(!_drawing)
        return;

    for(const SvgShape& shape : _drawing->_Shapes)
    {
        if(shape._Name.empty() || shape._Contours.empty())
            continue;

        Vector2
            lowest { shape._Contours.front()._Start },
            highest { lowest };

        for(const SvgContour& contour : shape._Contours)
        {
            lowest = Vector2::Minimum(lowest, contour._Start);
            highest = Vector2::Maximum(highest, contour._Start);

            for(const SvgSegment& segment : contour._Segments)
            {
                lowest = Vector2::Minimum(lowest, Vector2::Minimum(segment._End, Vector2::Minimum(segment._Control1, segment._Control2)));
                highest = Vector2::Maximum(highest, Vector2::Maximum(segment._End, Vector2::Maximum(segment._Control1, segment._Control2)));
            }
        }

        _namedPaths.push_back(SvgPathInfo { ._Name = shape._Name, ._Bounds = Vector4(lowest, highest - lowest) });
    }
}

const std::vector<RetroFuturaGUI::SvgPathInfo>& RetroFuturaGUI::SvgImage::GetNamedPaths() const
{
    if(SvgDrawMode::Mesh == _drawMode)
        return _namedPaths;

    static const std::vector<SvgPathInfo> empty;
    return _svgTexture ? _svgTexture->GetNamedPaths() : empty;
}

RetroFuturaGUI::Glow& RetroFuturaGUI::SvgImage::GetGlow()
{
    return _glow;
}

const RetroFuturaGUI::Glow& RetroFuturaGUI::SvgImage::GetGlow() const
{
    return _glow;
}