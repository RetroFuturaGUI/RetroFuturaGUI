/* The size of every GL_TEXTURE_2D the library allocates, by its GL name. Desktop GL could be asked (glGetTexLevelParameteriv),
   GLES 3.0 can't, so the size is kept when the texture gets its storage
*/
#pragma once
#include "GlApi.hpp"
#include "IntVector2.hpp"

namespace RetroFuturaGUI::TextureSizes
{
    /// @brief glTexImage2D for level 0 of the texture bound to GL_TEXTURE_2D, which keeps its size
    void Upload(const GLint internalFormat, const GLsizei width, const GLsizei height, const GLenum format, const GLenum type, const void* pixels);

    /// @brief The size the texture got last, 0 x 0 for one never uploaded through Upload
    IntVector2 Get(const GLuint texture);
}