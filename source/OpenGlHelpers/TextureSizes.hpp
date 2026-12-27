/* The size of every 2D texture the library allocates, by its ID. Desktop GL could be asked (glGetTexLevelParameteriv),
   GLES 3.0 can't, so the size is kept when the texture gets its storage
*/
#pragma once
#include "GlApi.hpp"
#include "IncludeHelper.hpp"
#include "IntVector2.hpp"

namespace RetroFuturaGUI::TextureSizes
{
#if !defined(RFG_RENDERER_LIBOGC)
    /// @brief glTexImage2D for level 0 of the texture bound to GL_TEXTURE_2D, which keeps its size
    void Upload(const GLint internalFormat, const GLsizei width, const GLsizei height, const GLenum format, const GLenum type, const void* pixels);
#endif

    /// @brief The size the texture got last, 0 x 0 for one never uploaded through Upload
    IntVector2 Get(const GLuint texture);
}