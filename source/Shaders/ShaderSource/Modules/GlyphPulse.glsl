// A text's glyph pulse (GlyphPulse): each glyph grows and turns around its cluster's middle as far as its value says. The
// values are spread over the text by the cluster's index, so every layer of a glyph (outline, shadow, glows) takes the same one

const int MaxPulseValues = 64; // GlyphPulse::_MaxValueCount

uniform int uPulseCount = 0;           // how many values there are, 0 while the glyphs rest
uniform float uPulseValues[MaxPulseValues];
uniform float uPulseLastCluster = 1.0; // the index of the text's last character, which takes the last value
uniform float uPulseScale;             // how much a value of 1 grows a glyph
uniform float uPulseTurn;              // and how far it turns it, in radians
uniform float uPulseGlow;              // how much of the layer's light depends on the value, for the glows

// The value a cluster takes, blended between the two around its place
float pulseValue(float clusterIndex)
{
    if(0 == uPulseCount)
        return 0.0;

    float place = clamp(clusterIndex / max(uPulseLastCluster, 1.0), 0.0, 1.0) * float(uPulseCount - 1);
    int first = int(place);
    int second = min(first + 1, uPulseCount - 1);
    return mix(uPulseValues[first], uPulseValues[second], place - float(first));
}

// Where a glyph corner sits at a value: scaled and turned around its cluster's middle
vec2 pulseGlyph(vec2 position, vec2 clusterMiddle, float value)
{
    if(0 == uPulseCount)
        return position;

    float angle = value * uPulseTurn;
    vec2 local = (position - clusterMiddle) * max(1.0 + value * uPulseScale, 0.05); // never down to nothing or inside out
    float cosine = cos(angle);
    float sine = sin(angle);
    return clusterMiddle + vec2(cosine * local.x - sine * local.y, sine * local.x + cosine * local.y);
}

// How far the fill blends toward the peak color, and how bright the layer is
vec2 pulseLook(float value)
{
    if(0 == uPulseCount)
        return vec2(0.0, 1.0);

    float amount = clamp(value, 0.0, 1.0);
    return vec2(amount, mix(1.0, amount, uPulseGlow));
}
