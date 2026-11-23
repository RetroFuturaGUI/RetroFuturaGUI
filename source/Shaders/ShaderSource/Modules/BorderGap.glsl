#include "EdgeGap.glsl"

#define MAX_BORDER_GAPS 255

uniform int uBorderGapCount;
uniform vec4 uBorderGaps[MAX_BORDER_GAPS]; // per gap: (edge + anchorFarCorner*4, offsetPx, lengthPx, repeat)

/* Tests scaledPos (pixels, local to the rectangle, origin at center) against the configured border gaps, each in the
   stripe of its edge between halfSize and innerHalfSize (see isInEdgeGap). */
bool isInBorderGap(vec2 scaledPos, vec2 halfSize, vec2 innerHalfSize)
{
    for (int i = 0; i < uBorderGapCount; ++i)
    {
        if (isInEdgeGap(uBorderGaps[i], scaledPos, halfSize, innerHalfSize))
            return true;
    }

    return false;
}
