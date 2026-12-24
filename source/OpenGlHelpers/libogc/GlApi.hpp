/* The GameCube draws with GX (<ogc/gx.h>), which has no OpenGL. A few headers shared by every renderer still name OpenGL's
   types, so those are here. No GL function is, so a GL call that slips into shared code doesn't compile
*/
#pragma once
#include <cstdint>

using GLuint = uint32_t;
using GLint = int32_t;
using GLsizei = int32_t;
using GLenum = uint32_t;
using GLboolean = uint8_t;
