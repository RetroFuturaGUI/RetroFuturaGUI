#version 330 core
uniform float uOpacity = 1.0; //Shader::OpacityScope's product, uploaded with every UseProgram
// A Surface3dGraph's mesh, colored by height: the color map's colors spread evenly from its first to its last, blended between
// neighbours. Unlike a gradient fill it doesn't wrap around, so heights beyond the range keep the end colors.

uniform int uNumColors;
uniform vec4 uColors[255];

in float vColorPosition;

out vec4 fragColor;

void main()
{
    float position = clamp(vColorPosition, 0.0, 1.0) * float(max(uNumColors - 1, 0));
    int first = min(int(floor(position)), uNumColors - 1);
    int second = min(first + 1, uNumColors - 1);

    fragColor = mix(uColors[first], uColors[second], fract(position));
    fragColor.a *= uOpacity;
}