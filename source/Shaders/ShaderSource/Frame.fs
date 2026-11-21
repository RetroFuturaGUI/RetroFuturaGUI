#version 330 core
uniform float uOpacity = 1.0; //Shader::OpacityScope's product, uploaded with every UseProgram
// A rectangle's outline, uBorderWidth wide. The FILL_ define picks the fill
#include "Modules/RoundedCorners.glsl"
#include "Modules/Raster.glsl"
#include "Modules/BorderGap.glsl"
#include "Modules/Glass.glsl"
#include "Modules/Image.glsl"

// Lays a fill color over what shows through it, nearest first: the frame's image, then the window behind the glass.
vec4 overBackground(vec4 color)
{
    if((uDIP & BACKGROUND_IMAGE) != 0)
        color = applyImage(color);

    if((uDIP & GLASS_EFFECT) == 0)
        return color;

    return applyGlass(color, glassUV());
}

#ifdef FILL_SOLID
#include "Fills/Solid.glsl"
#else
#include "Fills/Gradient.glsl"
#endif

uniform float uBorderWidth;

layout(location = 0) out vec4 Color;

void main()
{
    vec2 scaledPos = vLocalPos * uScale;
    vec2 halfSize = vec2(0.5) * uScale;
    vec2 innerHalfSize = halfSize - vec2(uBorderWidth);

    float cornerRadius = ((uDIP & ROUNDED_CORNERS) != 0) ? cornerRadiusAt(scaledPos) : 0.0; // each corner its own radius, so the outline follows the fill
    float innerRadius = max(cornerRadius - uBorderWidth * (isCutCornerAt(scaledPos) ? CUT_INSET_PER_WIDTH : 1.0), 0.0); // the inner edge's cut runs parallel to the outer one

    float outerDist = cornerShapeSDF(scaledPos, halfSize, cornerRadius);
    float innerDist = cornerShapeSDF(scaledPos, innerHalfSize, innerRadius);

    float coverage = edgeCoverage(outerDist) * (1.0 - edgeCoverage(innerDist)); // inside the outer edge, outside the inner one.

    if (uBorderWidth <= 0.0 || coverage <= 0.0 || isInBorderGap(scaledPos, halfSize, innerHalfSize))
        discard;

#ifdef FILL_SOLID
    vec4 finalColor = uColor; // no glass on a solid frame: the old border shader dropped it, so this keeps the look until that's decided

    if((uDIP & BACKGROUND_IMAGE) != 0)
        finalColor = applyImage(finalColor);
#else
    vec4 finalColor = fillColor();
#endif

    if((uDIP & RASTER) != 0)
        finalColor = applyRaster(finalColor, vLocalPos);

    Color = finalColor;
    Color.a *= coverage * uOpacity; //faded at its edges, and with the widget and whatever fades around it.
}
