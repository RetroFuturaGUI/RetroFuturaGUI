#version 330 core
// An SVG mesh placed like an SvgTexture's quad: its drawing spans 1 by 1 around the origin, its top at +0.5.
#include "Modules/Clip.glsl"

uniform mat4 uProjection;
uniform mat4 uFrame = mat4(1.0); // tilts the untilted layout into place: the FrameScopes around the draw.
uniform mat4 uScaling;
uniform mat4 uPosition;
uniform mat4 uRotation;
uniform vec2 uDrawingSize; // in the drawing's pixels, which the vertices are given in.

layout (location = 0) in vec2 aPosition; // in the drawing's pixels, y down as SVG has it.
layout (location = 1) in float aEdgeDistance; // how far inside the shape's edge, in the drawing's pixels.

out vec2 vTexCoord; // 0 .. 1 across the drawing, y up, as on an SvgTexture's quad, so fills lie the same in both.
out float vEdgeDistance;

void main()
{
	vTexCoord = vec2(aPosition.x / uDrawingSize.x, 1.0 - aPosition.y / uDrawingSize.y);
	vec4 placedPosition = uFrame * uPosition * uRotation * uScaling * vec4(vTexCoord - 0.5, 0.0, 1.0);
	gl_Position = uProjection * placedPosition;
	clipToScopes(placedPosition);
	vEdgeDistance = aEdgeDistance;
}
