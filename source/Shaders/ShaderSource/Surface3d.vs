#version 330 core
#include "Modules/Clip.glsl"
#include "Modules/VolumeClip.glsl"

// A Surface3dGraph's mesh: its points lie in the untilted layout, in pixels, and the FrameScopes around the draw place them,
// as they place a widget. Each point carries its height, which Surface3d.fs looks up in the color map.

uniform mat4 uProjection;
uniform mat4 uFrame = mat4(1.0); // places the untilted layout: the FrameScopes around the draw.
uniform vec2 uColorRange; // the heights the color map's first and last colors stand for.

layout (location = 0) in vec3 aPosition;
layout (location = 1) in float aHeight;

out float vColorPosition; // 0 at the color map's first color, 1 at its last.

void main()
{
    vec4 placedPosition = uFrame * vec4(aPosition, 1.0);
    gl_Position = uProjection * placedPosition;
    clipToScopes(placedPosition);
    clipToVolume(placedPosition);

    float span = uColorRange.y - uColorRange.x;
    vColorPosition = abs(span) > 1.0e-9 ? (aHeight - uColorRange.x) / span : 0.5; // a flat surface takes the map's middle.
}