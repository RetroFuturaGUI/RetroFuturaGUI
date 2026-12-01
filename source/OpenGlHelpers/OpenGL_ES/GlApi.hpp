/* The GL functions for the OpenGL_ES renderer. GLES 3.0, linked from the system's libGLESv3 with no loader.
   OpenGL/GlApi.hpp is its counterpart for desktop GL.

   A few names only desktop GL has are still named by code both renderers share, behind a check that keeps GLES away from
   them (ShaderDialect::HasGeometryShaders, for one). They are defined here with desktop GL's values so that code compiles
*/
#pragma once
#include <GLES3/gl3.h>

/// @brief Sets the depth range: GLES only has the float version
inline void rfgDepthRange(const float nearDepth, const float farDepth)
{
    glDepthRangef(nearDepth, farDepth);
}

#ifndef GL_GEOMETRY_SHADER
    #define GL_GEOMETRY_SHADER 0x8DD9
#endif