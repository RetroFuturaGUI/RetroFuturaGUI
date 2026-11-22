#version 330 core
uniform float uOpacity = 1.0; //Shader::OpacityScope's product, uploaded with every UseProgram
// An SVG mesh painted with the fill the FILL_ define picks, its edges smoothed over one screen pixel without multisampling.
// With GLOW, the band of an SvgImage's glow: full up to the edge and fading out over the glow's width.

uniform vec2 uScale = vec2(1.0); // the gradients span the drawing as they span an SvgTexture's quad, not its pixels.
#ifdef GLOW
uniform float uGlowWidth; // in the drawing's pixels, which may fall short of the band's while the width moves.
#endif

in float vEdgeDistance;

// Nothing shows through an SVG mesh's fill.
vec4 overBackground(vec4 color)
{
    return color;
}

#ifdef FILL_SOLID
#include "Fills/Solid.glsl"
#else
#include "Fills/Gradient.glsl"
#endif

out vec4 fragColor;

void main()
{
#ifdef GLOW
    // Fades out as the glows around rectangles and lines do.
    float coverage = 1.0 - smoothstep(0.0, max(uGlowWidth, 1.0e-6), -vEdgeDistance);
#else
    // How many of the drawing's pixels one screen pixel spans here, which holds under perspective too. The gradient's length,
    // not fwidth, whose |dx| + |dy| widens diagonal edges. Inside, past the band, the distance doesn't change and it is fully covered.
    float pixelSpan = length(vec2(dFdx(vEdgeDistance), dFdy(vEdgeDistance)));
    float coverage = clamp(0.5 + vEdgeDistance / max(pixelSpan, 1.0e-6), 0.0, 1.0);
#endif

    fragColor = fillColor();
    fragColor.a *= coverage * uOpacity; //faded at its edges, and with the widget and whatever fades around it.
}
