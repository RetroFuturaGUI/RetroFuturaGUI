/* Desktop GL. the shaders are written in its GLSL 3.30, and GL cuts to the clip planes itself */
#include "ShaderDialect.hpp"
#include "GlApi.hpp"
#include <algorithm>

std::string RetroFuturaGUI::ShaderDialect::Adapt(std::string source, const bool, const bool, std::vector<UniformDefault>&)
{
    return source;
}

void RetroFuturaGUI::ShaderDialect::SetUniformDefaults(const u32, const std::vector<UniformDefault>&)
{
}

bool RetroFuturaGUI::ShaderDialect::HasGeometryShaders()
{
    return true;
}

void RetroFuturaGUI::ShaderDialect::EnableClipPlanes(const u32 count, const u32 previousCount)
{
    for(u32 plane { std::min(count, previousCount) }; std::max(count, previousCount) > plane; ++plane)
    {
        if(count > plane)
            glEnable(GL_CLIP_DISTANCE0 + plane);
        else
            glDisable(GL_CLIP_DISTANCE0 + plane);
    }
}

const char* RetroFuturaGUI::ShaderDialect::GetClipPlaneCountUniform()
{
    return nullptr;
}