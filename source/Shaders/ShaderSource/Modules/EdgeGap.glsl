#include "PeriodicGap.glsl"

/* Tests scaledPos (pixels, local to the rectangle, origin at center) against one gap, packed as
   (edge + anchorFarCorner*4, offsetPx, lengthPx, repeat). The gap lies in its edge's stripe, between halfSize and
   innerHalfSize. It is defined in absolute pixels relative to one corner of its edge, so it keeps a fixed size and a fixed
   distance from that corner regardless of how the rectangle is resized - unlike a UV-based test, which would stretch with
   the rectangle. */
bool isInEdgeGap(vec4 gap, vec2 scaledPos, vec2 halfSize, vec2 innerHalfSize)
{
    int packedEdge = int(gap.x + 0.5); // edge in bits 0-1, anchorFarCorner in bit 2
    int edge = packedEdge & 3;
    bool anchorFar = (packedEdge & 4) != 0;
    float gapOffset = gap.y;
    float gapLength = gap.z;
    int repeat = int(gap.w);

    if (edge == 0 || edge == 2) // Top / Bottom: gap runs along X
    {
        bool inStripe = (edge == 0) ? (scaledPos.y > innerHalfSize.y) : (scaledPos.y < -innerHalfSize.y);
        if (!inStripe)
            return false;

        float d = anchorFar ? (halfSize.x - scaledPos.x) : (scaledPos.x + halfSize.x);
        return isInPeriodicGap(d, gapOffset, gapLength, repeat);
    }

    // Left / Right: gap runs along Y
    bool inStripe = (edge == 1) ? (scaledPos.x > innerHalfSize.x) : (scaledPos.x < -innerHalfSize.x);
    if (!inStripe)
        return false;

    float d = anchorFar ? (scaledPos.y + halfSize.y) : (halfSize.y - scaledPos.y);
    return isInPeriodicGap(d, gapOffset, gapLength, repeat);
}
