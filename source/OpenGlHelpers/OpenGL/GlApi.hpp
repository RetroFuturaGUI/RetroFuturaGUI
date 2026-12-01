/* The GL functions for the OpenGL renderer. desktop GL, loaded through glad once the first Surface's context exists
   (MultiWindow/Surface.cpp). OpenGL_ES/GlApi.hpp is its counterpart for GLES. CMake puts the renderer's folder on the
   include path, so "GlApi.hpp" finds the right one
*/
#pragma once
#include <glad/glad.h>

/// @brief Sets the depth range: desktop GL's double version, which every GL 3.3 has
inline void rfgDepthRange(const float nearDepth, const float farDepth)
{
    glDepthRange(nearDepth, farDepth);
}