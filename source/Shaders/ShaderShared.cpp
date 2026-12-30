#include "Shader.hpp"
#include <algorithm>
#include <utility>

RetroFuturaGUI::Shader::OpacityScope::OpacityScope(const f32 opacity)
    : _outerOpacity(_drawOpacity)
{
    _drawOpacity = _outerOpacity * std::clamp(opacity, 0.0f, 1.0f);
}

RetroFuturaGUI::Shader::OpacityScope::OpacityScope(const f32 opacity, const FrameComposition composition)
    : _outerOpacity(_drawOpacity)
{
    const f32 own { std::clamp(opacity, 0.0f, 1.0f) };
    _drawOpacity = FrameComposition::Instead == composition ? own : _outerOpacity * own;
}

RetroFuturaGUI::Shader::OpacityScope::~OpacityScope()
{
    _drawOpacity = _outerOpacity;
}

RetroFuturaGUI::Shader::FrameScope::FrameScope(const Matrix4& frame, const FrameComposition composition)
    : _outerFrame(_drawFrame)
{
    _drawFrame = FrameComposition::Inside == composition ? _outerFrame * frame : frame;
}

RetroFuturaGUI::Shader::FrameScope::~FrameScope()
{
    _drawFrame = _outerFrame;
}

const RetroFuturaGUI::Matrix4& RetroFuturaGUI::Shader::GetDrawFrame()
{
    return _drawFrame;
}

f32 RetroFuturaGUI::Shader::GetDrawOpacity()
{
    return _drawOpacity;
}

RetroFuturaGUI::Shader::ClipScope::ClipScope(const Vector4& box, const f32 depth, const Projection& projection)
    : _outerPlanes(_clipPlanes), _outerPlaneCount(_clipPlaneCount), _outerBox(_clipBox), _outerBoxFrame(_clipBoxFrame),
      _outerBoxView(_clipBoxView), _outerBoxDepth(_clipBoxDepth)
{
    Vector4 cut { box };

    if(0 < _clipPlaneCount && _clipBoxFrame == _drawFrame && _clipBoxDepth == depth && _clipBoxView == projection.GetProjectionMatrix())
    {
        // Seen as the rectangle inside. Their overlap takes that rectangle's planes
        const Vector2
            low { Vector2::Maximum(box.GetXY(), _clipBox.GetXY()) },
            high { Vector2::Minimum(box.GetXY() + box.GetZW(), _clipBox.GetXY() + _clipBox.GetZW()) };
        cut = Vector4(low, Vector2::Maximum(high - low, Vector2(0.0f)));
        _clipPlaneCount -= 4;
    }
    else if(_maxClipPlanes < _clipPlaneCount + 4)
    {
        // A third frame. The innermost rectangle so far stays, the outer one goes
        std::copy(_clipPlanes.begin() + 4, _clipPlanes.begin() + 8, _clipPlanes.begin());
        _clipPlaneCount = 4;
    }

    const std::array<Vector4, 4> planes { clipPlanesOf(cut, depth, _drawFrame, projection) };
    std::copy(planes.begin(), planes.end(), _clipPlanes.begin() + _clipPlaneCount);
    _clipPlaneCount += 4;
    _clipBox = cut;
    _clipBoxFrame = _drawFrame;
    _clipBoxView = projection.GetProjectionMatrix();
    _clipBoxDepth = depth;
    enableClipPlanes(_clipPlaneCount, _outerPlaneCount);
}

RetroFuturaGUI::Shader::ClipScope::~ClipScope()
{
    const u32 innerPlaneCount { _clipPlaneCount };
    _clipPlanes = _outerPlanes;
    _clipPlaneCount = _outerPlaneCount;
    _clipBox = _outerBox;
    _clipBoxFrame = _outerBoxFrame;
    _clipBoxView = _outerBoxView;
    _clipBoxDepth = _outerBoxDepth;
    enableClipPlanes(_clipPlaneCount, innerPlaneCount);
}

RetroFuturaGUI::Shader::ClipViewScope::ClipViewScope(const Projection& projection)
    : _outerPlanes(_clipPlanes), _outerBoxView(_clipBoxView)
{
    if(4 > _clipPlaneCount)
        return;

    const std::array<Vector4, 4> planes { clipPlanesOf(_clipBox, _clipBoxDepth, _clipBoxFrame, projection) };
    std::copy(planes.begin(), planes.end(), _clipPlanes.begin() + (_clipPlaneCount - 4));
    _clipBoxView = projection.GetProjectionMatrix();
}

RetroFuturaGUI::Shader::ClipViewScope::~ClipViewScope()
{
    _clipPlanes = _outerPlanes;
    _clipBoxView = _outerBoxView;
}

RetroFuturaGUI::Shader::UnclippedScope::UnclippedScope()
    : _outerPlaneCount(_clipPlaneCount)
{
    _clipPlaneCount = 0; //the planes stay where they are for the scopes around it
    enableClipPlanes(0, _outerPlaneCount);
}

RetroFuturaGUI::Shader::UnclippedScope::~UnclippedScope()
{
    _clipPlaneCount = _outerPlaneCount;
    enableClipPlanes(_clipPlaneCount, 0);
}

RetroFuturaGUI::Shader::VolumeClipScope::VolumeClipScope(const Vector3& center, const Vector3& halfSize)
    : _outerPlanes(_volumePlanes), _outerPlaneCount(_volumePlaneCount)
{
    //A face keeps the side the box lies on. Taken into the window through the frame, as the shaders measure placed positions
    const Matrix4 toPlaced { _drawFrame.GetInverse().GetTransposed() };
    uSize plane { 0 };

    for(uSize axis { 0 }; 3 > axis; ++axis)
    {
        for(const f32 side : { -1.0f, 1.0f })
        {
            Vector4 face { 0.0f };
            face[axis] = -side;
            face._W = side * center[axis] + halfSize[axis];
            _volumePlanes[plane] = toPlaced * face;
            ++plane;
        }
    }

    _volumePlaneCount = 6;
}

RetroFuturaGUI::Shader::VolumeClipScope::~VolumeClipScope()
{
    _volumePlanes = _outerPlanes;
    _volumePlaneCount = _outerPlaneCount;
}

RetroFuturaGUI::Shader::DepthClearScope::DepthClearScope(std::function<void()> clear)
    : _outerClear(std::move(_depthClear))
{
    _depthClear = std::move(clear);
}

RetroFuturaGUI::Shader::DepthClearScope::~DepthClearScope()
{
    _depthClear = std::move(_outerClear);
}

RetroFuturaGUI::Shader::DrawOverScope::DrawOverScope()
    : _outerTest(enableDepthTest(false))
{}

RetroFuturaGUI::Shader::DrawOverScope::~DrawOverScope()
{
    enableDepthTest(_outerTest);
}

void RetroFuturaGUI::Shader::ClearDepth()
{
    if(!_depthClear)
    {
        clearDepthBuffer();
        return;
    }

    _depthClear();
}

std::array<RetroFuturaGUI::Vector4, 4> RetroFuturaGUI::Shader::clipPlanesOf(const Vector4& box, const f32 depth, const Matrix4& frame, const Projection& projection)
{
    // The box's corners and middle where the frame places them. Counterclockwise from the bottom left. A frame that carries a
    // turned tab's content has a perspective of its own, so the place is divided by its w
    const auto place = [&frame, depth](const f32 x, const f32 y) { const Vector4 placed { frame * Vector4(x, y, depth, 1.0f) }; return placed.GetXYZ() / placed._W; };
    const std::array<Vector3, 4> corners { place(box._X, box._Y), place(box._X + box._Z, box._Y), place(box._X + box._Z, box._Y + box._W), place(box._X, box._Y + box._W) };
    const Vector3 middle { place(box._X + box._Z * 0.5f, box._Y + box._W * 0.5f) };
    std::array<Vector4, 4> planes {};

    for(uSize edge { 0 }; 4 > edge; ++edge)
    {
        // The plane holds the edge and the view or the orthographic direction the eye looks along
        const Vector3
            start { corners[edge] },
            end { corners[(edge + 1) % 4] },
            towardEye { projection.GetTowardEye(start) };
        Vector3 normal { (end - start).CrossProduct(towardEye) };
        const f32 normalLength { normal.GetLength() };

        if(1e-6f > normalLength)
        {
            planes[edge] = Vector4(0.0f, 0.0f, 0.0f, -1.0f); //seen edge-on (the box shows nothing)
            continue;
        }

        normal /= normalLength;

        if(0.0f > normal.DotProduct(middle - start))
            normal = -normal; //kept on the side the box lies on

        planes[edge] = Vector4(normal, -normal.DotProduct(start));
    }

    return planes;
}
