#version 330 core
// Erases what was drawn outside a shape: up to two rounded rectangles together. It writes how much of the pixel the shape
// covers, and the blending multiplies the window's colors and alpha by that (ShapeCut::Draw).
#include "Modules/RoundedCorners.glsl"

const int MAX_SHAPES = 2; // as ShapeCut::_maxShapeCount.

uniform int uShapeCount;
uniform vec4 uShapeBoxes[MAX_SHAPES]; // center and half size in pixels, from the quad's center, y up.
uniform vec4 uShapeCornerRadii[MAX_SHAPES]; // clockwise from the top-left, like uCornerRadii.
uniform int uShapeCutCorners; // four bits per shape, the first shape's lowest, each like uCutCorners.

layout(location = 0) out vec4 Color;

float shapeSDF(int shape, vec2 pixelPos)
{
    vec2 p = pixelPos - uShapeBoxes[shape].xy;
    float radius = cornerRadiusAt(p, uShapeCornerRadii[shape]);
    return cornerShapeSDF(p, uShapeBoxes[shape].zw, radius, (uShapeCutCorners >> (4 * shape)) & 15);
}

void main()
{
    vec2 pixelPos = vLocalPos * uScale;
    float distance = shapeSDF(0, pixelPos);

    for(int shape = 1; shape < uShapeCount; ++shape)
        distance = min(distance, shapeSDF(shape, pixelPos));

    float coverage = edgeCoverage(distance);

    if(coverage >= 1.0)
        discard; // inside, where the cut changes nothing.

    Color = vec4(coverage);
}
