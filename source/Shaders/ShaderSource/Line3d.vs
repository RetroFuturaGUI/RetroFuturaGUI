#version 330 core
#include "Modules/Clip.glsl"
#include "Modules/VolumeClip.glsl"

// A line through points in 3D, its width in screen pixels however far away or turned it is. As Line.vs, one instance per segment
// from Point1 to Point2, with Point0 and Point3 the points around it, read from one buffer at four offsets. Every point is first
// taken onto the screen, and the line is widened there, so Line.fs measures its edge and its glow in screen pixels.
//
// Each instance draws 9 vertices as triangles: 0 to 5 are the segment's quad (or a glow's box), 6 to 8 the bevel that fills the
// outer side of a turn too sharp to miter. A vertex that isn't needed lies on top of the others, so its triangle has no area.
// The vertices are placed with w = 1, after the division, so what Line.fs gets runs evenly across the screen.

uniform mat4 uProjection;
uniform mat4 uFrame = mat4(1.0); // places the untilted layout: the FrameScopes around the draw.
uniform vec4 uViewport; // x, y, width and height, in screen pixels.
uniform float uLineThickness; // the line's full width, in pixels
uniform float uGlowWidth = 0.0; // above 0, the strip is a glow around the line, which Line.fs measures from the line's shape

layout (location = 0) in vec3 Point0;
layout (location = 1) in vec3 Point1;
layout (location = 2) in vec3 Point2;
layout (location = 3) in vec3 Point3;

#ifdef COLOR_MAP
// The heights of the segment's two points, which Line.fs looks up in the color map, as Surface3d.vs does a surface's.
uniform vec2 uColorRange; // the heights the color map's first and last colors stand for.
layout (location = 4) in float Height1;
layout (location = 5) in float Height2;
out float v_ColorPosition; // 0 at the color map's first color, 1 at its last.

vec4 gPlaced2; // the segment's end, to tell which of the two a vertex belongs to.
float
    gColorPosition1,
    gColorPosition2;

float colorPositionOf(float height)
{
    float span = uColorRange.y - uColorRange.x;
    return abs(span) > 1.0e-9 ? (height - uColorRange.x) / span : 0.5;
}
#endif

out float v_Distance; // signed distance from the line's center, in pixels - Line.fs fades the edge with it
out vec2 v_Position; // where the fragment lies on the screen, in pixels - a glow measures from here
flat out vec4
    v_PreviousPiece, // the pieces of the line around this segment on the screen, from xy to zw, which a glow measures from
    v_Piece,
    v_NextPiece;
flat out vec2 v_HasNeighbours; // x: a piece before this one, y: one after it. Where there's none, the line ends square

const float kFeather = 1.0;       // pixels added on each side, for the anti-aliased edge to fade out in
const float kMiterLimit = 0.75;   // turns sharper than this (the cosine between the segments below -kMiterLimit) get a bevel instead
const float kEpsilon = 0.0001;

// A point on the screen: xy in pixels, z its depth after the division, w below 0 when it lies behind the eye
vec4 toScreen(vec4 placed)
{
    vec4 clip = uProjection * placed;

    if (clip.w <= kEpsilon)
        return vec4(0.0, 0.0, 0.0, -1.0);

    vec3 normalized = clip.xyz / clip.w;
    return vec4(uViewport.xy + (normalized.xy * 0.5 + 0.5) * uViewport.zw, normalized.z, 1.0);
}

// Places the vertex at a screen point, at the depth of the segment's end it belongs to, clipped where that end is placed
void place(vec2 screen, float depth, vec4 placed, float distance)
{
#ifdef COLOR_MAP
    v_ColorPosition = placed == gPlaced2 ? gColorPosition2 : gColorPosition1;
#endif
    v_Distance = distance;
    v_Position = screen;
    gl_Position = vec4((screen - uViewport.xy) / uViewport.zw * 2.0 - 1.0, depth, 1.0);
    clipToScopes(placed);
    clipToVolume(placed);
}

// Puts the vertex outside the view, so its triangle draws nothing
void dropVertex()
{
#ifdef COLOR_MAP
    v_ColorPosition = 0.0;
#endif
    v_Distance = 0.0;
    v_Position = vec2(0.0);
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
    clipToScopes(vec4(0.0, 0.0, 0.0, 1.0));
    clipToVolume(vec4(0.0, 0.0, 0.0, 1.0));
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
    vec4
        placed1 = uFrame * vec4(Point1, 1.0),
        placed2 = uFrame * vec4(Point2, 1.0),
        s0 = toScreen(uFrame * vec4(Point0, 1.0)),
        s1 = toScreen(placed1),
        s2 = toScreen(placed2),
        s3 = toScreen(uFrame * vec4(Point3, 1.0));

#ifdef COLOR_MAP
    gPlaced2 = placed2;
    gColorPosition1 = colorPositionOf(Height1);
    gColorPosition2 = colorPositionOf(Height2);
#endif

    v_PreviousPiece = vec4(0.0);
    v_Piece = vec4(0.0);
    v_NextPiece = vec4(0.0);
    v_HasNeighbours = vec2(0.0);

    // A segment reaching behind the eye isn't drawn
    if (s1.w < 0.0 || s2.w < 0.0)
    {
        dropVertex();
        return;
    }

    // A neighbour behind the eye counts as none, so the segment ends square there
    vec2
        p1 = s1.xy,
        p2 = s2.xy,
        p0 = s0.w < 0.0 ? p1 : s0.xy,
        p3 = s3.w < 0.0 ? p2 : s3.xy;
    float
        z1 = s1.z,
        z2 = s2.z;
    int corner = gl_VertexID;

    // Every vertex sets every output, so the flat ones agree whichever vertex provokes the triangle
    v_PreviousPiece = vec4(p0, p1);
    v_Piece = vec4(p1, p2);
    v_NextPiece = vec4(p2, p3);
    v_HasNeighbours = vec2(length(p1 - p0) > kEpsilon ? 1.0 : 0.0, length(p3 - p2) > kEpsilon ? 1.0 : 0.0);

    if (length(p2 - p1) < kEpsilon)
    {
        place(p1, z1, placed1, 0.0);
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

    // A glow: a box around the segment reaching halfWidth past its sides and ends, as in Line.vs
    if (uGlowWidth > 0.0)
    {
        if (corner >= 6)
        {
            place(p1, z1, placed1, 0.0);
            return;
        }

        vec2
            along = v1 * halfWidth,
            across = vec2(-along.y, along.x);
        vec2 corners[4] = vec2[4](p1 - along + across, p1 - along - across, p2 + along + across, p2 + along - across);
        bool isStart = quadCorner < 2;
        place(corners[quadCorner], isStart ? z1 : z2, isStart ? placed1 : placed2, 0.0);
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

    // The bevel: too sharp to miter, so the start is cut square, and the gap on the outer side of the turn is filled
    if (corner >= 6)
    {
        if (!isStartBeveled)
        {
            place(p1, z1, placed1, 0.0);
            return;
        }

        float outerSide = dot(v0, n1) > 0.0 ? 1.0 : -1.0;

        if (corner == 6)
            place(p1 + outerSide * halfWidth * n0, z1, placed1, outerSide * halfWidth);
        else if (corner == 7)
            place(p1 + outerSide * halfWidth * n1, z1, placed1, outerSide * halfWidth);
        else
            place(p1, z1, placed1, 0.0);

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
        place(p1 + miterStartLength * miterStart, z1, placed1, halfWidth);
    else if (quadCorner == 1)
        place(p1 - miterStartLength * miterStart, z1, placed1, -halfWidth);
    else if (quadCorner == 2)
        place(p2 + miterEndLength * miterEnd, z2, placed2, halfWidth);
    else
        place(p2 - miterEndLength * miterEnd, z2, placed2, -halfWidth);
}
