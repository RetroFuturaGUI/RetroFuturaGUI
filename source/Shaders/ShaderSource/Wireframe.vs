#version 330 core
#include "Modules/Clip.glsl"
#include "Modules/VolumeClip.glsl"
// A model's triangles, placed as Texture.vs places them, and how far each fragment lies from their edges. Works without a
// geometry shader, which GLES 3.0 doesn't have: Mesh::setupWireframe hands every corner its whole triangle.
//
// Each corner carries its triangle's corners at 0, 2 and 4, and after each one what lies beyond the edge to the next: the corner of
// the polygon's other half where the edge splits the polygon, or the corner itself where it is the polygon's edge. aCorner says
// which of the three corners this vertex is, aInnerEdges which edges split a polygon (a bit each).

uniform mat4 uFrame = mat4(1.0); // tilts the untilted layout into place: the FrameScopes around the draw.
uniform mat4 uScaling;
uniform mat4 uPosition;
uniform mat4 uRotation;
uniform mat4 uProjection;
uniform vec4 uViewport; // x, y, width and height, in screen pixels.

layout (location = 0) in vec3 aTriangle0;
layout (location = 1) in vec3 aTriangle1;
layout (location = 2) in vec3 aTriangle2;
layout (location = 3) in vec3 aTriangle3;
layout (location = 4) in vec3 aTriangle4;
layout (location = 5) in vec3 aTriangle5;
layout (location = 6) in vec2 aTexCoord;
layout (location = 7) in float aCorner;
layout (location = 8) in float aInnerEdges;

out vec2 vTexCoord; // the model's own texture coordinates, which the gradients run along.
out vec3 v_Edges; // per edge, 0 along it and 1 at the corner across from it.
flat out int v_InnerEdges; // a bit per edge that splits a polygon.
flat out vec2 v_OtherHalves[9]; // per such edge, its start, the other half's corner and its end, in screen pixels.
flat out int v_ShownHalves; // a bit per edge whose other half lies beside this triangle on the screen.

float sideOf(vec2 point, vec2 start, vec2 end)
{
	vec2 along = end - start;
	vec2 offset = point - start;
	return along.x * offset.y - along.y * offset.x;
}

void main()
{
	mat4 toPlaced = uFrame * uPosition * uRotation * uScaling;
	vec4 placedPositions[6] = vec4[6](toPlaced * vec4(aTriangle0, 1.0), toPlaced * vec4(aTriangle1, 1.0), toPlaced * vec4(aTriangle2, 1.0),
		toPlaced * vec4(aTriangle3, 1.0), toPlaced * vec4(aTriangle4, 1.0), toPlaced * vec4(aTriangle5, 1.0));
	vec4 clipPositions[6];
	vec2 screenPositions[6];

	for(int index = 0; index < 6; ++index)
	{
		clipPositions[index] = uProjection * placedPositions[index];
		screenPositions[index] = uViewport.xy + (clipPositions[index].xy / clipPositions[index].w * 0.5 + 0.5) * uViewport.zw;
	}

	int innerEdges = int(aInnerEdges + 0.5);
	int shownHalves = 0;

	for(int edge = 0; edge < 3; ++edge)
	{
		int start = edge * 2;
		int beyond = start + 1;
		int end = (start + 2) % 6;
		int across = (start + 4) % 6;
		v_OtherHalves[edge * 3] = screenPositions[start];
		v_OtherHalves[edge * 3 + 1] = screenPositions[beyond];
		v_OtherHalves[edge * 3 + 2] = screenPositions[end];

		if((innerEdges & (1 << edge)) == 0)
			continue;

		// Behind the eye it has no place on the screen, and folded over the edge it lies behind this triangle or before it.
		bool isInFront = min(min(clipPositions[start].w, clipPositions[beyond].w), clipPositions[end].w) > 1.0e-4;
		bool isBeside = sideOf(screenPositions[beyond], screenPositions[start], screenPositions[end]) * sideOf(screenPositions[across], screenPositions[start], screenPositions[end]) < 0.0;

		if(isInFront && isBeside)
			shownHalves |= 1 << edge;
	}

	// The edge across from a corner starts at the next one
	int corner = int(aCorner + 0.5);
	gl_Position = clipPositions[corner * 2];
	clipToScopes(placedPositions[corner * 2]);
	clipToVolume(placedPositions[corner * 2]);
	vTexCoord = aTexCoord;
	v_Edges = vec3(2 == corner, 0 == corner, 1 == corner);
	v_InnerEdges = innerEdges;
	v_ShownHalves = shownHalves;
}
