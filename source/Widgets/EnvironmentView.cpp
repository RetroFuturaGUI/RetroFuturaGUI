#include "EnvironmentView.hpp"
#include "TextureSizes.hpp"
#include "Surface.hpp"
#include "Shader.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <array>
#include <cmath>

RetroFuturaGUI::EnvironmentView::EnvironmentView(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::EnvironmentView;
    _plane = std::make_unique<Plane>(projection);
    useTransitions({ _plane.get() });

    //The picture keeps its IDs for the view's whole life; a new size only gives them new storage
    glGenTextures(1, &_pictureTexture);
    glBindTexture(GL_TEXTURE_2D, _pictureTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
    glGenRenderbuffers(1, &_depthBuffer);
    _framebuffer = std::make_unique<Framebuffer>([texture = _pictureTexture, depthBuffer = _depthBuffer]()
        {
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depthBuffer);
        });

    if(!_plane)
        return;

    _plane->SetColors(_planeColors);
    _plane->SetBackgroundImageTextureID(_pictureTexture);
    _plane->SetBackgroundImagePremultiplied(true); //drawn into by GL, as the window is
}

RetroFuturaGUI::EnvironmentView::~EnvironmentView()
{
    SetWorld(nullptr);
    glDeleteTextures(1, &_pictureTexture);
    glDeleteRenderbuffers(1, &_depthBuffer);
}

void RetroFuturaGUI::EnvironmentView::Draw()
{
    Environment* world { _world.Get() };

    if(!world)
        return;

    if(!_plane)
        return;

    if(!_framebuffer)
        return;

    if(0.0f >= _size.x || 0.0f >= _size.y)
        return;

    if(!isWorldSeen())
        return;

    renderWorld(*world, getPictureSize());
    _plane->Draw();
}

bool RetroFuturaGUI::EnvironmentView::isWorldSeen() const
{
    if(CameraMode::OffAxis != _cameraMode)
        return true;

    //From the side the window faces, as a screen standing there is only seen from its front
    const glm::vec3 facing { glm::cross(_screenLowerRight - _screenLowerLeft, _screenUpperLeft - _screenLowerLeft) };
    return 0.0f < glm::dot(_eye - _screenLowerLeft, facing);
}

glm::i32vec2 RetroFuturaGUI::EnvironmentView::getPictureSize() const
{
    //The view's corners where they land in the window, through its tilt and the window's perspective. Counterclockwise from the bottom left
    const glm::mat4 toClip { _projection.GetProjectionMatrix() * Shader::GetDrawFrame() };
    const glm::vec2
        halfSize { glm::vec2(_size) * 0.5f },
        resolution { _projection.GetResolution() };
    const f32 contentScale { Surface::GetCurrentContentScale() }; //in the framebuffer's pixels, more of them on a dense screen
    const glm::i32vec2 laidOutSize { std::max(1L, std::lround(_size.x * contentScale)), std::max(1L, std::lround(_size.y * contentScale)) };
    std::array<glm::vec2, 4> corners {};
    const std::array<glm::vec2, 4> offsets { glm::vec2(-1.0f, -1.0f), glm::vec2(1.0f, -1.0f), glm::vec2(1.0f, 1.0f), glm::vec2(-1.0f, 1.0f) };

    for(uSize corner = 0; 4 > corner; ++corner)
    {
        const glm::vec4 clip { toClip * glm::vec4(glm::vec2(_position) + offsets[corner] * halfSize, _position.z, 1.0f) };

        if(1e-6f >= clip.w)
            return laidOutSize; //a corner behind the eye: the laid out size is as good a guess as any

        corners[corner] = (glm::vec2(clip) / clip.w * 0.5f + 0.5f) * resolution;
    }

    //As many pixels along each side as it spans at its longer edge, so nothing that shows is magnified
    const f32
        width { std::max(glm::distance(corners[0], corners[1]), glm::distance(corners[3], corners[2])) * contentScale },
        height { std::max(glm::distance(corners[0], corners[3]), glm::distance(corners[1], corners[2])) * contentScale };
    const i32 maxSide { getMaxPictureSide() };
    return glm::i32vec2(std::clamp(static_cast<i32>(std::lround(width)), 1, maxSide), std::clamp(static_cast<i32>(std::lround(height)), 1, maxSide));
}

i32 RetroFuturaGUI::EnvironmentView::getMaxPictureSide()
{
    static const i32 maxSide { []() { GLint size { 0 }; glGetIntegerv(GL_MAX_TEXTURE_SIZE, &size); return std::min(4096, std::max(1, static_cast<i32>(size))); }() };
    return maxSide;
}

void RetroFuturaGUI::EnvironmentView::SetWorld(Environment* world)
{
    Environment* previous { _world.Get() };

    if(previous)
        std::erase(previous->_views, this);

    _world = world;

    if(!world)
        return;

    world->_views.push_back(this);
}

RetroFuturaGUI::Environment* RetroFuturaGUI::EnvironmentView::GetWorld() const
{
    return _world.Get();
}

void RetroFuturaGUI::EnvironmentView::SetCamera(const glm::vec3& eye, const glm::vec3& target, const glm::vec3& up)
{
    _eye = eye;
    _target = target;
    _up = up;
}

const glm::vec3& RetroFuturaGUI::EnvironmentView::GetEye() const
{
    return _eye;
}

const glm::vec3& RetroFuturaGUI::EnvironmentView::GetTarget() const
{
    return _target;
}

const glm::vec3& RetroFuturaGUI::EnvironmentView::GetUp() const
{
    return _up;
}

void RetroFuturaGUI::EnvironmentView::SetPerspective(const f32 fieldOfView)
{
    _cameraMode = CameraMode::Perspective;
    _fieldOfView = std::clamp(fieldOfView, 1.0f, 179.0f);
}

f32 RetroFuturaGUI::EnvironmentView::GetFieldOfView() const
{
    return _fieldOfView;
}

void RetroFuturaGUI::EnvironmentView::SetOrthographic(const f32 height)
{
    _cameraMode = CameraMode::Orthographic;
    _orthographicHeight = 0.0f < height ? height : _orthographicHeight;
}

f32 RetroFuturaGUI::EnvironmentView::GetOrthographicHeight() const
{
    return _orthographicHeight;
}

void RetroFuturaGUI::EnvironmentView::SetScreen(const glm::vec3& lowerLeft, const glm::vec3& lowerRight, const glm::vec3& upperLeft)
{
    _cameraMode = CameraMode::OffAxis;
    _screenLowerLeft = lowerLeft;
    _screenLowerRight = lowerRight;
    _screenUpperLeft = upperLeft;
}

void RetroFuturaGUI::EnvironmentView::SetEye(const glm::vec3& eye)
{
    _eye = eye;
}

RetroFuturaGUI::CameraMode RetroFuturaGUI::EnvironmentView::GetCameraMode() const
{
    return _cameraMode;
}

bool RetroFuturaGUI::EnvironmentView::IsDrawingWorld()
{
    return _isDrawingWorld;
}

void RetroFuturaGUI::EnvironmentView::applySize(const glm::vec3& size)
{
    IWidget::applySize(size);

    if(!_plane)
        return;

    _plane->SetSize(glm::vec2(size));
}

void RetroFuturaGUI::EnvironmentView::applyPosition(const glm::vec3& position)
{
    IWidget::applyPosition(position);

    if(!_plane)
        return;

    _plane->SetPosition(position);
}

bool RetroFuturaGUI::EnvironmentView::interactWorld(const bool isPressHeld)
{
    Environment* world { _world.Get() };

    if(!world)
        return false;

    if(!_isEnabledFlag || 0.0f >= _size.x || 0.0f >= _size.y)
        return false;

    if(!isWorldSeen())
        return false;

    glm::vec2 viewWindowPoint { 0.0f };
    const std::optional<glm::vec2> onView { getPointerOnView(isPressHeld, viewWindowPoint) };

    if(!onView)
        return false;

    //The world's widgets cast this point back through their projection, which the camera stands in for meanwhile
    const glm::vec2 resolution { glm::max(world->_viewProjection.GetResolution(), glm::vec2(1.0f)) };
    _viewPointer = ViewPointer { ._World = world, ._WindowPoint = (*onView * 0.5f + 0.5f) * resolution, ._Window = _parentWindow, ._ViewWindowPoint = viewWindowPoint };
    world->interactThrough(getCamera(_size.x / _size.y, *world));
    _viewPointer.reset();
    return true;
}

std::optional<glm::vec2> RetroFuturaGUI::EnvironmentView::getPointerOnView(const bool anywhere, glm::vec2& outWindowPoint) const
{
    const PointerState pointer { readPointer() };
    outWindowPoint = pointer._WindowPosition;

    if(!pointer._HasPosition || pointer._IsCaptured)
        return std::nullopt;

    if(!anywhere && !isPointInside(pointer._Position))
        return std::nullopt;

    return (pointer._Position - glm::vec2(_position)) / (glm::vec2(_size) * 0.5f);
}

void RetroFuturaGUI::EnvironmentView::renderWorld(Environment& world, const glm::i32vec2& pixelSize)
{
    sizePicture(pixelSize);

    GLint
        previousFramebuffer { 0 },
        viewport[4] {};
    GLfloat clearColor[4] {};
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFramebuffer);
    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetFloatv(GL_COLOR_CLEAR_VALUE, clearColor);
    const GLboolean hadScissorTest { glIsEnabled(GL_SCISSOR_TEST) };

    _framebuffer->Bind();
    glViewport(0, 0, pixelSize.x, pixelSize.y);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f); //see-through where the world shows nothing
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    {
        //In the world's own place and at full opacity: the picture then shows tilted, cut and faded with the view
        const Shader::FrameScope frame { glm::mat4(1.0f), Shader::FrameComposition::Instead };
        const Shader::OpacityScope opacity { 1.0f, Shader::FrameComposition::Instead };
        const Shader::UnclippedScope unclipped {};
        _isDrawingWorld = true;
        world.drawThrough(getCamera(_size.x / _size.y, world)); //the view's own shape. The picture is stretched back onto it
        _isDrawingWorld = false;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    glClearColor(clearColor[0], clearColor[1], clearColor[2], clearColor[3]);

    if(hadScissorTest)
        glEnable(GL_SCISSOR_TEST);
}

void RetroFuturaGUI::EnvironmentView::sizePicture(const glm::i32vec2& pixelSize)
{
    if(pixelSize == _pictureSize)
        return;

    _pictureSize = pixelSize;
    glBindTexture(GL_TEXTURE_2D, _pictureTexture);
    TextureSizes::Upload(GL_RGBA8, pixelSize.x, pixelSize.y, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, _depthBuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, pixelSize.x, pixelSize.y);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
}

glm::mat4 RetroFuturaGUI::EnvironmentView::getCamera(const f32 aspect, const Environment& world) const
{
    const f32 worldRadius { glm::length(world.GetExtent()) };

    if(CameraMode::OffAxis == _cameraMode)
        return getOffAxisCamera(world, worldRadius);

    const f32
        distance { glm::length(_eye - _target) },
        reach { distance + 2.0f * worldRadius + 1.0f }; //the whole world behind the target
    const glm::mat4 view { glm::lookAt(_eye, _target, _up) };

    if(CameraMode::Orthographic == _cameraMode)
    {
        const f32
            halfHeight { _orthographicHeight * 0.5f },
            halfWidth { halfHeight * aspect };
        return glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, -reach, reach) * view;
    }

    const f32 nearPlane { std::max(distance * 0.01f, 0.001f) };
    return glm::perspective(glm::radians(_fieldOfView), aspect, nearPlane, reach) * view;
}

glm::mat4 RetroFuturaGUI::EnvironmentView::getOffAxisCamera(const Environment& world, const f32 worldRadius) const
{
    //The window's own right, up and the way it faces, toward the eye
    const glm::vec3
        right { glm::normalize(_screenLowerRight - _screenLowerLeft) },
        up { glm::normalize(_screenUpperLeft - _screenLowerLeft) },
        facing { glm::normalize(glm::cross(right, up)) },
        toLowerLeft { _screenLowerLeft - _eye },
        toLowerRight { _screenLowerRight - _eye },
        toUpperLeft { _screenUpperLeft - _eye };

    //An eye on or behind the window's plane sees nothing through it, so it stays a hair in front
    const f32 distance { std::max(-glm::dot(toLowerLeft, facing), 0.001f) };

    //As far as the world's own perspective reaches, so the room's far end shows here as on the main screen
    const f32 scale { world.GetScale() };
    const f32 worldReach { 0.0f < scale ? world.GetPerspective() * _farDistanceFactor / scale : 0.0f };
    const f32
        nearPlane { std::max(distance * 0.05f, 0.001f) },
        farPlane { std::max(distance + 2.0f * worldRadius + 1.0f, worldReach + glm::length(_eye)) },
        toNearPlane { nearPlane / distance };

    const glm::mat4 projection { glm::frustum(
        glm::dot(right, toLowerLeft) * toNearPlane, glm::dot(right, toLowerRight) * toNearPlane,
        glm::dot(up, toLowerLeft) * toNearPlane, glm::dot(up, toUpperLeft) * toNearPlane,
        nearPlane, farPlane) };

    //Turns the world so the window lies square to the camera, then moves the eye to the origin
    const glm::mat4 squaring { glm::transpose(glm::mat4(glm::vec4(right, 0.0f), glm::vec4(up, 0.0f), glm::vec4(facing, 0.0f), glm::vec4(0.0f, 0.0f, 0.0f, 1.0f))) };
    return projection * squaring * glm::translate(glm::mat4(1.0f), -_eye);
}

const std::optional<RetroFuturaGUI::EnvironmentView::ViewPointer>& RetroFuturaGUI::EnvironmentView::getViewPointer()
{
    return _viewPointer;
}

RetroFuturaGUI::Surface* RetroFuturaGUI::EnvironmentView::redirectWindow(Surface* window)
{
    if(!_viewPointer || !_viewPointer->_World)
        return window;

    if(window != _viewPointer->_World->GetParentWindow())
        return window;

    return _viewPointer->_Window;
}
