#version 330 core
uniform float uOpacity = 1.0; //Shader::OpacityScope's product, uploaded with every UseProgram
// The lines along the edges of a model's polygons, painted with the fill the FILL_ define picks. With GLOW, the light around
// those lines on the model's surface: full at a line and fading out over the glow's width.

uniform vec2 uScale = vec2(1.0); // the gradients span the texture coordinates.
uniform float uPixelScale; // the screen pixels one pixel of the layout takes, times its distance to the eye.
uniform float uLineWidth; // in pixels of the layout, so it shrinks with the distance.
#ifdef GLOW
uniform float uGlowWidth; // likewise.
#endif

in vec3 gs_Edges;
flat in int gs_InnerEdges;
flat in vec2 gs_OtherHalves[9];
flat in int gs_ShownHalves;

// Nothing shows through a wireframe's fill.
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

float distanceToSegment(vec2 point, vec2 start, vec2 end)
{
    vec2 along = end - start;
    vec2 offset = point - start;
    return length(offset - along * clamp(dot(offset, along) / max(dot(along, along), 1.0e-6), 0.0, 1.0));
}

// How far the fragment lies from the polygon's nearest edge, in screen pixels. Divided by the distance to the eye, the edges'
// values change evenly across the screen, so the distance is exact under perspective too. The edges of the polygon's other
// half count as well, so both halves agree where they meet.
float distanceToEdge()
{
    vec3 edges = gs_Edges * gl_FragCoord.w;
    vec3 across = dFdx(edges);
    vec3 down = dFdy(edges);
    float nearest = 1.0e9;

    for(int edge = 0; edge < 3; ++edge)
    {
        if(0 == ((gs_InnerEdges >> edge) & 1))
        {
            nearest = min(nearest, edges[edge] / max(length(vec2(across[edge], down[edge])), 1.0e-12));
            continue;
        }

        if(0 == ((gs_ShownHalves >> edge) & 1))
            continue;

        vec2 corner = gs_OtherHalves[edge * 3 + 1];
        nearest = min(nearest, distanceToSegment(gl_FragCoord.xy, gs_OtherHalves[edge * 3], corner));
        nearest = min(nearest, distanceToSegment(gl_FragCoord.xy, corner, gs_OtherHalves[edge * 3 + 2]));
    }

    return nearest;
}

void main()
{
    float distance = distanceToEdge();
    float pixelSize = uPixelScale * gl_FragCoord.w;
    float halfWidth = 0.5 * uLineWidth * pixelSize;

    // What is thinner than a screen pixel takes one whole pixel, and grows fainter instead, so it doesn't flicker far away.
#ifdef GLOW
    float reach = uGlowWidth * pixelSize;
    float coverage = (1.0 - smoothstep(0.0, max(reach, 1.0), distance - halfWidth)) * min(reach, 1.0);
#else
    float coverage = clamp(max(halfWidth, 0.5) + 0.5 - distance, 0.0, 1.0) * min(2.0 * halfWidth, 1.0);
#endif

    if(coverage <= 0.0)
        discard;

    fragColor = fillColor();
    fragColor.a *= coverage * uOpacity; //faded at its edges, and with the widget and whatever fades around it.
}
