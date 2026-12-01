#version 330 core
#include "Modules/Clip.glsl"

// One instance per segment of the line, from Point1 to Point2. Point0 and Point3 are the points before and after it, which decide
// how its ends are cut so that consecutive segments meet without a gap. Polyline repeats the first and last point, so at the ends
// of the line the neighbour coincides and the end is cut square. Polyline hands the four points in as one buffer read at four
// offsets, a point further each, so instance i sees the points i to i + 3.
//
// Each instance draws 9 vertices as triangles: 0 to 5 are the segment's quad (or a glow's box), 6 to 8 the bevel that fills the
// outer side of a turn too sharp to miter. A vertex that isn't needed lies on top of the others, so its triangle has no area.
// Works without a geometry shader, which GLES 3.0 doesn't have.

uniform mat4 uPosition;
uniform mat4 uScaling;
uniform mat4 uRotation;
uniform mat4 uProjection;
uniform mat4 uFrame = mat4(1.0); // tilts the untilted layout into place: the FrameScopes around the draw.
uniform float uLineThickness; // the line's full width, in pixels
uniform float uGlowWidth = 0.0; // above 0, the strip is a glow around the line, which Line.fs measures from the line's shape

layout (location = 0) in vec2 Point0;
layout (location = 1) in vec2 Point1;
layout (location = 2) in vec2 Point2;
layout (location = 3) in vec2 Point3;

out float v_Distance; // signed distance from the line's center, in pixels - Line.fs fades the edge with it
out vec2 v_Position; // where the fragment lies in the line's own plane, in pixels - a glow measures from here
flat out vec4
    v_PreviousPiece, // the pieces of the line around this segment, from xy to zw, which a glow measures from
    v_Piece,
    v_NextPiece;
flat out vec2 v_HasNeighbours; // x: a piece before this one, y: one after it. Where there's none, the line ends square

const float kFeather = 1.0;       // pixels added on each side, for the anti-aliased edge to fade out in
const float kMiterLimit = 0.75;   // turns sharper than this (the cosine between the segments below -kMiterLimit) get a bevel instead, as a miter would spike far out
const float kEpsilon = 0.0001;

// Places the vertex. Line.gs widened the line in world space, after the scaling, so its thickness stays in pixels however the
// line is stretched; this does the same
void place(vec2 position, float z, float distance)
{
    v_Distance = distance;
    v_Position = position;
    vec4 placedPosition = uFrame * vec4(position, z, 1.0);
    gl_Position = uProjection * placedPosition;
    clipToScopes(placedPosition);
}

// The direction from one point to the next, or fallback where they coincide
vec2 directionOr(vec2 from, vec2 to, vec2 fallback)
{
    vec2 direction = to - from;
    float directionLength = length(direction);
    return directionLength > kEpsilon ? direction / directionLength : fallback;
}

void main()
{
    mat4 toWorld = uPosition * uRotation * uScaling;
    vec4
        w0 = toWorld * vec4(Point0, 0.0, 1.0),
        w1 = toWorld * vec4(Point1, 0.0, 1.0),
        w2 = toWorld * vec4(Point2, 0.0, 1.0),
        w3 = toWorld * vec4(Point3, 0.0, 1.0);
    vec2
        p0 = w0.xy,
        p1 = w1.xy,
        p2 = w2.xy,
        p3 = w3.xy;
    float
        z1 = w1.z,
        z2 = w2.z;
    int corner = gl_VertexID;

    // Every vertex sets every output, so the flat ones agree whichever vertex provokes the triangle
    v_PreviousPiece = vec4(p0, p1);
    v_Piece = vec4(p1, p2);
    v_NextPiece = vec4(p2, p3);
    v_HasNeighbours = vec2(length(p1 - p0) > kEpsilon ? 1.0 : 0.0, length(p3 - p2) > kEpsilon ? 1.0 : 0.0);

    if (length(p2 - p1) < kEpsilon)
    {
        place(p1, z1, 0.0);
        return;
    }

    vec2
        v1 = normalize(p2 - p1),
        v0 = directionOr(p0, p1, v1),
        v2 = directionOr(p2, p3, v1),
        n0 = vec2(-v0.y, v0.x),
        n1 = vec2(-v1.y, v1.x),
        n2 = vec2(-v2.y, v2.x);
    float halfWidth = uLineThickness * 0.5 + kFeather;

    // The quad's corners in the order of its two triangles: 0 1 2, then 2 1 3
    const int quadCorners[6] = int[6](0, 1, 2, 2, 1, 3);
    int quadCorner = corner < 6 ? quadCorners[corner] : 0;

    // A glow: a box around the segment reaching halfWidth past its sides and ends, which holds its whole glow, square ends and
    // joints included. Line.fs measures each fragment from the segment and its neighbours, so where boxes overlap they agree
    if (uGlowWidth > 0.0)
    {
        if (corner >= 6)
        {
            place(p1, z1, 0.0);
            return;
        }

        vec2
            along = v1 * halfWidth,
            across = vec2(-along.y, along.x);
        vec2 corners[4] = vec2[4](p1 - along + across, p1 - along - across, p2 + along + across, p2 + along - across);
        float depths[4] = float[4](z1, z1, z2, z2);
        place(corners[quadCorner], depths[quadCorner], 0.0);
        return;
    }

    // Start: the miter bisects the turn from the previous segment, lengthened so the edges stay halfWidth from the center
    vec2 miterStart = n1;
    float miterStartLength = halfWidth;
    bool isStartBeveled = dot(v0, v1) < -kMiterLimit;

    if (!isStartBeveled)
    {
        miterStart = normalize(n0 + n1);
        miterStartLength = halfWidth / dot(miterStart, n1);
    }

    // The bevel: too sharp to miter, so the start is cut square, and the gap on the outer side of the turn is filled. The
    // previous segment cut its end square as well (see the end below), so the bevel spans from its corner to this one's
    if (corner >= 6)
    {
        if (!isStartBeveled)
        {
            place(p1, z1, 0.0);
            return;
        }

        float outerSide = dot(v0, n1) > 0.0 ? 1.0 : -1.0;

        if (corner == 6)
            place(p1 + outerSide * halfWidth * n0, z1, outerSide * halfWidth);
        else if (corner == 7)
            place(p1 + outerSide * halfWidth * n1, z1, outerSide * halfWidth);
        else
            place(p1, z1, 0.0);

        return;
    }

    // End: the same towards the next segment, which draws the bevel there if the turn is too sharp
    vec2 miterEnd = n1;
    float miterEndLength = halfWidth;

    if (dot(v1, v2) >= -kMiterLimit)
    {
        miterEnd = normalize(n1 + n2);
        miterEndLength = halfWidth / dot(miterEnd, n1);
    }

    if (quadCorner == 0)
        place(p1 + miterStartLength * miterStart, z1, halfWidth);
    else if (quadCorner == 1)
        place(p1 - miterStartLength * miterStart, z1, -halfWidth);
    else if (quadCorner == 2)
        place(p2 + miterEndLength * miterEnd, z2, halfWidth);
    else
        place(p2 - miterEndLength * miterEnd, z2, -halfWidth);
}
