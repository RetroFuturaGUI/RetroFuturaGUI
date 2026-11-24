#version 330 core
#include "Modules/Clip.glsl"
layout (triangles_adjacency) in;
layout (triangle_strip, max_vertices = 3) out;

// Each primitive is one triangle, its corners at 0, 2 and 4. After each corner comes what lies beyond the edge to the next one:
// the corner of the polygon's other half where the edge splits the polygon, or the corner itself where it is the polygon's edge.

uniform mat4 uProjection;
uniform vec4 uViewport; // x, y, width and height, in screen pixels.

in vec4 vs_PlacedPosition[];
in vec2 vs_TexCoord[];
flat in int vs_Vertex[];
out vec2 vTexCoord; // the model's own texture coordinates, which the gradients run along.
out vec3 gs_Edges; // per edge, 0 along it and 1 at the corner across from it.
flat out int gs_InnerEdges; // a bit per edge that splits a polygon.
flat out vec2 gs_OtherHalves[9]; // per such edge, its start, the other half's corner and its end, in screen pixels.
flat out int gs_ShownHalves; // a bit per edge whose other half lies beside this triangle on the screen.

float sideOf(vec2 point, vec2 start, vec2 end)
{
	vec2 along = end - start;
	vec2 offset = point - start;
	return along.x * offset.y - along.y * offset.x;
}

void main()
{
	vec4 clipPositions[6];
	vec2 screenPositions[6];

	for(int index = 0; index < 6; ++index)
	{
		clipPositions[index] = uProjection * vs_PlacedPosition[index];
		screenPositions[index] = uViewport.xy + (clipPositions[index].xy / clipPositions[index].w * 0.5 + 0.5) * uViewport.zw;
	}

	int innerEdges = 0;
	int shownHalves = 0;
	vec2 otherHalves[9];

	for(int edge = 0; edge < 3; ++edge)
	{
		int start = edge * 2;
		int beyond = start + 1;
		int end = (start + 2) % 6;
		int across = (start + 4) % 6;
		otherHalves[edge * 3] = screenPositions[start];
		otherHalves[edge * 3 + 1] = screenPositions[beyond];
		otherHalves[edge * 3 + 2] = screenPositions[end];

		if(vs_Vertex[start] == vs_Vertex[beyond])
			continue;

		innerEdges |= 1 << edge;

		// Behind the eye it has no place on the screen, and folded over the edge it lies behind this triangle or before it.
		bool isInFront = min(min(clipPositions[start].w, clipPositions[beyond].w), clipPositions[end].w) > 1.0e-4;
		bool isBeside = sideOf(screenPositions[beyond], screenPositions[start], screenPositions[end]) * sideOf(screenPositions[across], screenPositions[start], screenPositions[end]) < 0.0;

		if(isInFront && isBeside)
			shownHalves |= 1 << edge;
	}

	for(int corner = 0; corner < 3; ++corner)
	{
		// Every vertex sets every output, since they are undefined after EmitVertex. The edge across from a corner starts at
		// the next one.
		gl_Position = clipPositions[corner * 2];
		clipToScopes(vs_PlacedPosition[corner * 2]);
		vTexCoord = vs_TexCoord[corner * 2];
		gs_Edges = vec3(2 == corner, 0 == corner, 1 == corner);
		gs_InnerEdges = innerEdges;
		gs_ShownHalves = shownHalves;
		gs_OtherHalves = otherHalves;
		EmitVertex();
	}

	EndPrimitive();
}
