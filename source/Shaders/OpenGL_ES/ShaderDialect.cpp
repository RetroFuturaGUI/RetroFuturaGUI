/* GLES 3.0: the GLSL 3.30 sources load as GLSL ES 3.00, with every type's precision given and RFG_GLES defined, so a source can
tell the two apart. GLES has no clip distances, so a fragment shader whose vertex shader cuts to the ClipScopes gets a main
of its own around the shader's. It throws away what lies outside the planes in use, then runs the shader's main */
#include "ShaderDialect.hpp"
#include "GlApi.hpp"
#include <regex>

namespace
{
    /* Flush left on purpose: a raw string keeps its indentation, and nothing may come before #version. No line end after
     the last line, since it takes the place of the source's #version line, whose line end stays */
    constexpr const char* esHeader
    {
R"(#version 300 es
#define RFG_GLES
precision highp float;
precision highp int;
precision highp sampler2D;
precision highp sampler3D;
precision highp sampler2DArray;
precision highp samplerCube;)"
    };

    constexpr const char* clippingMain
    {
R"(
in vec4 vRfgClipPosition;
uniform vec4 uClipPlanes[8];
uniform int uRfgClipPlaneCount;

void main()
{
    for(int plane = 0; plane < 8; ++plane)
    {
        if(plane >= uRfgClipPlaneCount)
            break;

        if(0.0 > dot(uClipPlanes[plane], vRfgClipPosition))
            discard;
    }

    rfgShaderMain();
}
)"
    };
}

namespace
{
    /// @brief The numbers in a starting value: 1.0, 2, true, vec2(1.0), mat4(1.0)
    std::vector<f32> readValues(const std::string& expression)
    {
        if("true" == expression)
            return { 1.0f };

        if("false" == expression)
            return { 0.0f };

        static const std::regex number { R"([-+]?[0-9]*\.?[0-9]+(?:[eE][-+]?[0-9]+)?)" };
        std::vector<f32> values {};

        for(std::sregex_iterator match { expression.begin(), expression.end(), number }; std::sregex_iterator {} != match; ++match)
            values.push_back(std::stof(match->str()));

        return values;
    }

    /// @brief Takes the starting values out of the uniforms' declarations, which GLSL ES refuses, and keeps them
    std::string takeUniformDefaults(const std::string& source, std::vector<RetroFuturaGUI::ShaderDialect::UniformDefault>& uniformDefaults)
    {
        static const std::regex initializedUniform { R"(uniform\s+(\w+)\s+(\w+)\s*=\s*([^;]+);)" };
        std::string result {};
        auto rest { source.cbegin() };

        for(std::sregex_iterator match { source.begin(), source.end(), initializedUniform }; std::sregex_iterator {} != match; ++match)
        {
            result.append(rest, (*match)[0].first);
            result += "uniform " + (*match)[1].str() + " " + (*match)[2].str() + ";";
            uniformDefaults.push_back({ ._Type = (*match)[1].str(), ._Name = (*match)[2].str(), ._Values = readValues((*match)[3].str()) });
            rest = (*match)[0].second;
        }

        result.append(rest, source.cend());
        return result;
    }
}

std::string RetroFuturaGUI::ShaderDialect::Adapt(std::string source, const bool isFragmentStage, const bool isClippedByVertexStage, std::vector<UniformDefault>& uniformDefaults)
{
    const uSize versionStart { source.find("#version") };

    if(std::string::npos == versionStart)
        return source;

    const uSize versionEnd { source.find('\n', versionStart) };
    source.replace(versionStart, std::string::npos == versionEnd ? std::string::npos : versionEnd - versionStart, esHeader);
    source = takeUniformDefaults(source, uniformDefaults);

    if(!isFragmentStage || !isClippedByVertexStage)
        return source;

    static const std::regex shaderMain { R"(\bvoid\s+main\s*\(\s*(void)?\s*\))" };
    source = std::regex_replace(source, shaderMain, "void rfgShaderMain()");
    source += clippingMain;
    return source;
}

void RetroFuturaGUI::ShaderDialect::SetUniformDefaults(const u32 programId, const std::vector<UniformDefault>& uniformDefaults)
{
    if(uniformDefaults.empty())
        return;

    glUseProgram(programId);

    for(const UniformDefault& uniform : uniformDefaults)
    {
        const GLint location { glGetUniformLocation(programId, uniform._Name.c_str()) };

        if(-1 == location || uniform._Values.empty())
            continue;

        const std::vector<f32>& values { uniform._Values };
        const auto component { [&values](const uSize index) { return index < values.size() ? values[index] : values.front(); } };

        if("float" == uniform._Type)
            glUniform1f(location, values.front());
        else if("int" == uniform._Type || "bool" == uniform._Type)
            glUniform1i(location, static_cast<GLint>(values.front()));
        else if("vec2" == uniform._Type)
            glUniform2f(location, component(0), component(1));
        else if("vec3" == uniform._Type)
            glUniform3f(location, component(0), component(1), component(2));
        else if("vec4" == uniform._Type)
            glUniform4f(location, component(0), component(1), component(2), component(3));
        else if("mat4" == uniform._Type)
        {
            //mat4(x) is x along the diagonal, the only form the shaders use
            const f32 diagonal { values.front() };
            const f32 matrix[16] { diagonal, 0.0f, 0.0f, 0.0f, 0.0f, diagonal, 0.0f, 0.0f, 0.0f, 0.0f, diagonal, 0.0f, 0.0f, 0.0f, 0.0f, diagonal };
            glUniformMatrix4fv(location, 1, GL_FALSE, matrix);
        }
    }

    glUseProgram(0);
}

bool RetroFuturaGUI::ShaderDialect::HasGeometryShaders()
{
    return false;
}

void RetroFuturaGUI::ShaderDialect::EnableClipPlanes(const u32, const u32)
{
}

const char* RetroFuturaGUI::ShaderDialect::GetClipPlaneCountUniform()
{
    return "uRfgClipPlaneCount";
}