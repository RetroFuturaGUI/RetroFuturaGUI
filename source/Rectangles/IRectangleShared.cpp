#include "IRectangle.hpp"
#include <algorithm>

RetroFuturaGUI::IRectangle::IRectangle(Projection* projection)
    : _projection(*projection)
{
    if(0 == _rectangleCount)
        createQuad();

    ++_rectangleCount;
}

RetroFuturaGUI::IRectangle::~IRectangle()
{
    --_rectangleCount;

    if(0 == _rectangleCount)
        deleteQuad();
}

void RetroFuturaGUI::IRectangle::SetSize(const Vector2& size)
{
    _scale = size;
    _scalingMatrix = Matrix4::Scaling(Vector3(_scale, 1.0f));
}

void RetroFuturaGUI::IRectangle::SetPosition(const Vector3& position)
{
    _position = position;
    _translationMatrix = Matrix4::Translation(_position);
}

void RetroFuturaGUI::IRectangle::SetRotation(const Vector3& rotation)
{
    _rotation = rotation;
    _rotationMatrix = Matrix4::Rotation(_rotation);
}

const RetroFuturaGUI::Vector2& RetroFuturaGUI::IRectangle::GetSize() const
{
    return _scale;
}

const RetroFuturaGUI::Vector3& RetroFuturaGUI::IRectangle::GetPosition() const
{
    return _position;
}

const RetroFuturaGUI::Vector3& RetroFuturaGUI::IRectangle::GetRotation() const
{
    return _rotation;
}

RetroFuturaGUI::Projection& RetroFuturaGUI::IRectangle::GetProjection() const
{
    return _projection;
}

void RetroFuturaGUI::IRectangle::SetCornerRadii(const Vector4& radii)
{
    if(radii == _cornerRadii)
        return;

    _cornerRadii = radii;
    const bool isInstant
    {
        !_transitionSettings || !_hasShownCornerRadii
        || 0 >= Transitions::Resolve(*_transitionSettings, TransitionProperty::CornerRadii)._Duration.count()
    };

    if(isInstant)
    {
        _isCornerRadiiTransitionRunning = false;
        _shownCornerRadii = _cornerRadii;
        setRoundedCornersFeature(isRounded(_cornerRadii));
        return;
    }

    _fromCornerRadii = _shownCornerRadii; //from where the corners are now, which is midway when the last transition hasn't arrived yet
    _cornerRadiiTransitionStart = std::chrono::steady_clock::now();
    _isCornerRadiiTransitionRunning = true;
    setRoundedCornersFeature(isRounded(_fromCornerRadii) || isRounded(_cornerRadii));
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::IRectangle::GetCornerRadii() const
{
    return _cornerRadii;
}

void RetroFuturaGUI::IRectangle::SetCutCorners(const CutCorners corners)
{
    _cutCorners = corners;
}

RetroFuturaGUI::CutCorners RetroFuturaGUI::IRectangle::GetCutCorners() const
{
    return _cutCorners;
}

void RetroFuturaGUI::IRectangle::SetSkew(const f32 degrees)
{
    _skew = degrees;
}

f32 RetroFuturaGUI::IRectangle::GetSkew() const
{
    return _skew;
}

f32 RetroFuturaGUI::IRectangle::GetLowestAlpha() const
{
    if(_colors.empty())
        return 0.0f;

    f32 lowest { 1.0f };

    for(const glm::vec4& color : _colors)
        lowest = (std::min)(lowest, color.a);

    return (std::max)(0.0f, lowest);
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::IRectangle::GetShownCornerRadii() const
{
    return _shownCornerRadii;
}

void RetroFuturaGUI::IRectangle::updateShownCornerRadii()
{
    _hasShownCornerRadii = true;

    if(!_isCornerRadiiTransitionRunning)
        return;

    if(!_transitionSettings)
        return;

    const f32 progress
    {
        Transitions::GetProgress(_cornerRadiiTransitionStart, std::chrono::steady_clock::now(),
                                 Transitions::Resolve(*_transitionSettings, TransitionProperty::CornerRadii))
    };

    if(1.0f > progress)
    {
        _shownCornerRadii = Vector4::Interpolate(_fromCornerRadii, _cornerRadii, progress);
        return;
    }

    _isCornerRadiiTransitionRunning = false;
    _shownCornerRadii = _cornerRadii;
    setRoundedCornersFeature(isRounded(_cornerRadii));
}

void RetroFuturaGUI::IRectangle::setRoundedCornersFeature(const bool rounded)
{
    if(rounded)
        _shaderFeatureDIP |= ShaderFeatures::RoundedCorners;
    else
        _shaderFeatureDIP &= ~ShaderFeatures::RoundedCorners;
}

bool RetroFuturaGUI::IRectangle::isRounded(const Vector4& radii)
{
    return 0.0f < radii._X || 0.0f < radii._Y || 0.0f < radii._Z || 0.0f < radii._W;
}

void RetroFuturaGUI::IRectangle::SetEdgeCutouts(std::span<const glm::vec4> packedGaps, const f32 depth)
{
    _edgeCutouts.assign(packedGaps.begin(), packedGaps.begin() + static_cast<std::ptrdiff_t>(std::min(packedGaps.size(), _maxEdgeCutoutCount)));
    _edgeCutoutDepth = std::max(depth, 0.0f);
}
