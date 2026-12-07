// Cuts what is drawn to the VolumeClipScope around it (Shader::VolumeClipScope), a box in 3D such as a GraphHolder's. The
// vertex only hands its place over; Shader gives the fragment shader a main of its own, which throws away what lies outside
// the box's planes. Cut per fragment, it leaves the clip distances to the ClipScopes.
out vec4 vRfgVolumePosition;

// Hands the vertex's place in the window before the projection to the fragment shader's cut.
void clipToVolume(vec4 placedPosition)
{
    vRfgVolumePosition = placedPosition;
}
