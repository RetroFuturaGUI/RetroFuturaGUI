#version 330 core
uniform float uOpacity = 1.0; //Shader::OpacityScope's product, uploaded with every UseProgram

out vec4 FragColor;
in vec2 TexCoord;

uniform sampler2D uTexture;
uniform int uIsPlain = 0; // a model's mesh without a texture is painted in its material's color instead.
uniform vec4 uPlainColor = vec4(1.0);
uniform vec4 uTint = vec4(1.0); // a model's color: what it paints a mesh in, or tints the texture with

void main()
{
	FragColor = (0 != uIsPlain ? uPlainColor : texture(uTexture, TexCoord)) * uTint;
	FragColor.a *= uOpacity; //faded with the widget and whatever fades around it
}