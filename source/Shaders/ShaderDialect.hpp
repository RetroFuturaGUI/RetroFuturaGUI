/* What differs between the renderers' shading languages and clipping. The shaders are written once, in GLSL 3.30. the
   OpenGL renderer takes them as they are (OpenGL/ShaderDialect.cpp), the OpenGL_ES renderer rewrites them to GLSL ES 3.00
   as they load (OpenGL_ES/ShaderDialect.cpp)
*/
#pragma once
#include "config.hpp"
#include <string>
#include <vector>

namespace RetroFuturaGUI::ShaderDialect
{
    /// @brief A uniform's starting value, which the source gives it (uniform float uOpacity = 1.0). GLSL ES can't, so it is
    ///        taken out of the source and set once the program is linked
    struct UniformDefault
    {
        std::string
            _Type {},
            _Name {};
        std::vector<f32> _Values {};
    };

    /// @brief Turns a shader's source, includes and defines already in, into the renderer's language
    /// @param isFragmentStage Whether it is a fragment shader
    /// @param isClippedByVertexStage Whether the program's vertex shader cuts to the ClipScopes (clipToScopes). GLES has no clip
    ///        distances, so its fragment shader then does the cutting
    /// @param uniformDefaults Gets the starting values taken out of the source, for SetUniformDefaults
    std::string Adapt(std::string source, const bool isFragmentStage, const bool isClippedByVertexStage, std::vector<UniformDefault>& uniformDefaults);

    /// @brief Gives a linked program the starting values Adapt took out of its sources
    void SetUniformDefaults(const u32 programId, const std::vector<UniformDefault>& uniformDefaults);

    /// @brief Whether the renderer runs geometry shaders. GLES 3.0 doesn't
    bool HasGeometryShaders();

    /// @brief Switches the clip planes from previousCount to count on or off, for the planes GL cuts by itself
    void EnableClipPlanes(const u32 count, const u32 previousCount);

    /// @brief The uniform a fragment shader that cuts by itself reads the number of planes from, or nullptr where GL cuts
    const char* GetClipPlaneCountUniform();
}