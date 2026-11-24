#version 330 core
// A model's triangles, placed as Texture.vs places them. Wireframe.gs tells how far each fragment lies from their edges.

uniform mat4 uFrame = mat4(1.0); // tilts the untilted layout into place: the FrameScopes around the draw.
uniform mat4 uScaling;
uniform mat4 uPosition;
uniform mat4 uRotation;

layout (location = 0) in vec4 aPosition;
layout (location = 1) in vec2 aTexCoord;

out vec4 vs_PlacedPosition;
out vec2 vs_TexCoord;
flat out int vs_Vertex;

void main()
{
	vs_PlacedPosition = uFrame * uPosition * uRotation * uScaling * aPosition;
	vs_TexCoord = aTexCoord;
	vs_Vertex = gl_VertexID;
}
