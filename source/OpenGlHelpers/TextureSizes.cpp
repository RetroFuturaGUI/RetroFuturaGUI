#include "TextureSizes.hpp"
#include <unordered_map>

namespace
{
    //GL hands a deleted texture's name out again, and the next upload then puts the new size in its place
    std::unordered_map<GLuint, glm::ivec2>& sizes()
    {
        static std::unordered_map<GLuint, glm::ivec2> textureSizes {};
        return textureSizes;
    }
}

void RetroFuturaGUI::TextureSizes::Upload(const GLint internalFormat, const GLsizei width, const GLsizei height, const GLenum format, const GLenum type, const void* pixels)
{
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, type, pixels);
    GLint bound { 0 };
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
    sizes()[static_cast<GLuint>(bound)] = glm::ivec2(width, height);
}

glm::ivec2 RetroFuturaGUI::TextureSizes::Get(const GLuint texture)
{
    const auto found { sizes().find(texture) };
    return sizes().end() == found ? glm::ivec2(0) : found->second;
}