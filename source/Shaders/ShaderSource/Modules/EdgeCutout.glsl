#include "EdgeGap.glsl"

#define MAX_EDGE_CUTOUTS 8 // as IRectangle::_maxEdgeCutoutCount; few, since a plane's shader holds many other uniforms.

uniform int uEdgeCutoutCount;
uniform vec4 uEdgeCutouts[MAX_EDGE_CUTOUTS]; // the gaps of the border lying over the shape, packed as the border's are.
uniform float uEdgeCutoutDepth; // how far in from the edges they cut: the border's width. 0 cuts nothing.

/* Whether scaledPos (pixels, local to the shape, origin at center) lies under a gap of the border over the shape, so what
   lies behind shows through the gap as it does through the border. */
bool isInEdgeCutout(vec2 scaledPos, vec2 halfSize)
{
    if (uEdgeCutoutDepth <= 0.0)
        return false;

    for (int i = 0; i < uEdgeCutoutCount && i < MAX_EDGE_CUTOUTS; ++i)
    {
        if (isInEdgeGap(uEdgeCutouts[i], scaledPos, halfSize, halfSize - vec2(uEdgeCutoutDepth)))
            return true;
    }

    return false;
}
