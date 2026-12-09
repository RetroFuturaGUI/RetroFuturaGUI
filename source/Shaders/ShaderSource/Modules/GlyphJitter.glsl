// A text's glyph jitter (GlyphJitter): each glyph moves, scales and turns around its cluster's middle by itself. A pose's
// random values come from the cluster's index, the pose's number and the text's seed, so every layer of a glyph (outline,
// shadow, glows) takes the same pose and nothing is stored per glyph

uniform int uGlyphJitter = 0;  // 1 while the glyphs jitter, or go back to rest
uniform vec4 uJitterFromRanges; // the pose glided from: how far it moves along X and Y, in pixels, and scales along X and Y
uniform vec2 uJitterFromTurn;   // and how far it turns, in radians, and 1 when X and Y scale individually
uniform vec4 uJitterToRanges;   // the pose shown, or glided to
uniform vec2 uJitterToTurn;
uniform int uJitterFromPose;
uniform int uJitterToPose;
uniform int uJitterSeed;
uniform float uJitterProgress = 1.0; // how far the glide has come, eased; 1 in step mode

// Mixes a number's bits thoroughly, so neighboring indices and poses draw unrelated values
uint jitterHash(uint value)
{
    value ^= value >> 16u;
    value *= 0x7feb352du;
    value ^= value >> 15u;
    value *= 0x846ca68bu;
    value ^= value >> 16u;
    return value;
}

// One of a pose's random values, -1 .. 1
float jitterRandom(uint key, uint channel)
{
    return float(jitterHash(key + channel * 0x9e3779b9u) >> 8u) / 8388607.5 - 1.0;
}

// The offset (xy), the scale (zw) and the turn of one cluster in one pose, at the given ranges
vec4 jitterPose(uint cluster, int pose, vec4 ranges, vec2 turn, out float angle)
{
    uint key = jitterHash(cluster ^ jitterHash(uint(pose) ^ jitterHash(uint(uJitterSeed))));
    float scaleX = jitterRandom(key, 2u);
    float scaleY = 0.5 < turn.y ? jitterRandom(key, 3u) : scaleX; // one factor keeps the glyph's shape
    angle = jitterRandom(key, 4u) * turn.x;
    return vec4(vec2(jitterRandom(key, 0u), jitterRandom(key, 1u)) * ranges.xy, vec2(1.0) + vec2(scaleX, scaleY) * ranges.zw);
}

// Where a glyph corner sits in the pose shown: scaled and turned around its cluster's middle, then moved
vec2 jitterGlyph(vec2 position, vec2 clusterMiddle, float clusterIndex)
{
    if(0 == uGlyphJitter)
        return position;

    uint cluster = uint(clusterIndex + 0.5);
    float fromAngle;
    float toAngle;
    vec4 from = jitterPose(cluster, uJitterFromPose, uJitterFromRanges, uJitterFromTurn, fromAngle);
    vec4 to = jitterPose(cluster, uJitterToPose, uJitterToRanges, uJitterToTurn, toAngle);
    vec4 pose = mix(from, to, uJitterProgress);
    float angle = mix(fromAngle, toAngle, uJitterProgress);

    vec2 local = (position - clusterMiddle) * pose.zw;
    float cosine = cos(angle);
    float sine = sin(angle);
    return clusterMiddle + vec2(cosine * local.x - sine * local.y, sine * local.x + cosine * local.y) + pose.xy;
}
