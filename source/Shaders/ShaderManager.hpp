#pragma once
#include <array>
#include <memory>
#include "Shader.hpp"

namespace RetroFuturaGUI
{
    class ShaderManager
    {
    public:
        /// @brief Get the shader of a Plane with the given fill
        /// @return Reference to the Plane Shader object for that fill
        static Shader& GetPlaneShader(FillType fillType);

        /// @brief Get the shader of a WavePlane with the given fill, which is a Plane's shader with the wave line
        /// @return Reference to the WavePlane Shader object for that fill
        static Shader& GetWavePlaneShader(FillType fillType);

        /// @brief Get the shader of a Frame with the given fill
        /// @return Reference to the Frame Shader object for that fill
        static Shader& GetFrameShader(FillType fillType);

        /// @brief Get the shader of a ShadowRectangle with the given fill
        /// @return Reference to the drop shadow Shader object for that fill
        static Shader& GetShadowShader(FillType fillType);

        /// @brief Get the shader of a GlowRectangle with the given fill, which is the drop shadow's with GLOW
        /// @return Reference to the glow Shader object for that fill
        static Shader& GetGlowShader(FillType fillType);

        /// @brief Get the shader of an InnerGlowRectangle with the given fill, which is the drop shadow's with INNER_GLOW
        /// @return Reference to the inner glow Shader object for that fill
        static Shader& GetInnerGlowShader(FillType fillType);

        /// @brief Get the shader of a ColorField with the given shape
        /// @return Reference to the ColorField Shader object for that shape
        static Shader& GetColorFieldShader(ColorFieldShape shape);

        /// @brief Get the shader of a ShapeCut, which writes how much of each pixel its shapes cover
        /// @return Reference to the ShapeCut Shader object
        static Shader& GetShapeCutShader();

        /// @brief Get the line fill shader
        /// @return Reference to the line fill Shader object
        static Shader& GetLineFillShader();

        /// @brief Get the shader of a Polyline3d: a line widened on the screen
        /// @return Reference to the 3D line Shader object
        static Shader& GetLine3dShader();

        /// @brief Get the shader of a Polyline3d colored by its points' heights through a color map.
        /// @return Reference to the 3D line Shader object with a color map
        static Shader& GetLine3dColorMapShader();

        /// @brief Get the shader of a Surface3dGraph. Its mesh, colored by height
        /// @return Reference to the 3D surface Shader object
        static Shader& GetSurface3dShader();

        /// @brief Get the shader of a Text with the given fill
        /// @return Reference to the Text Shader object for that fill
        static Shader& GetTextShader(FillType fillType);

        /// @brief Get the texture fill shader
        /// @return Reference to the texture fill Shader object
        static Shader& GetTextureFillShader();

        /// @brief Get the SVG mask solid fill shader
        /// @return Reference to the SVG mask solid fill Shader object
        static Shader& GetSvgMaskSolidFillShader();

        /// @brief Get the SVG mask linear shift shader
        /// @return Reference to the SVG mask linear shift Shader object
        static Shader& GetSvgMaskLinearShiftShader();

        /// @brief Get the SVG mask radial shift shader
        /// @return Reference to the SVG mask radial shift Shader object
        static Shader& GetSvgMaskRadialShiftShader();

        /// @brief Get the SVG mask conic shift shader
        /// @return Reference to the SVG mask conic shift Shader object
        static Shader& GetSvgMaskConicShiftShader();

        /// @brief Get the shader of an SVG Mesh with the given fill, which smooths the mesh's edges by their distance.
        /// @return Reference to the SVG mesh Shader object for that fill
        static Shader& GetSvgMeshShader(FillType fillType);

        /// @brief Get the shader of an SvgImage's glow band with the given fill, which fades the band out by its distance.
        /// @return Reference to the SVG mesh glow Shader object for that fill
        static Shader& GetSvgMeshGlowShader(FillType fillType);

        /// @brief Get the shader of a Model's wireframe with the given fill, which draws the lines along its polygons' edges.
        /// @return Reference to the wireframe Shader object for that fill
        static Shader& GetWireframeShader(FillType fillType);

        /// @brief Get the shader of the glow of a Model's wireframe with the given fill, which is the wireframe's with GLOW.
        /// @return Reference to the wireframe glow Shader object for that fill
        static Shader& GetWireframeGlowShader(FillType fillType);

        /// @brief Get the YUV to RGB shader, which converts decoded video pictures into an RGBA texture
        /// @return Reference to the YUV to RGB Shader object
        static Shader& GetYuvToRgbShader();

        /// @brief Initialize the ShaderManager and compile all shaders
        static void Init();

    private:
        ShaderManager() = default;
        ~ShaderManager() = default;
        ShaderManager(const ShaderManager&) = delete;
        ShaderManager(ShaderManager&&) = delete;
        auto operator=(const ShaderManager&) = delete;
        auto operator=(ShaderManager&&) = delete;
        static ShaderManager& GetInstance()
        {
            static ShaderManager Instance;
            return Instance;
        }
        
        static void compileShaders();
        static constexpr uSize _fillTypeCount { 4 }; //solid, linear shift, radial and hue star
        static constexpr uSize _colorFieldShapeCount { 2 };
        static inline std::array<std::unique_ptr<Shader>, _fillTypeCount> _planeShaders;
        static inline std::array<std::unique_ptr<Shader>, _fillTypeCount> _wavePlaneShaders;
        static inline std::array<std::unique_ptr<Shader>, _fillTypeCount> _frameShaders;
        static inline std::array<std::unique_ptr<Shader>, _fillTypeCount> _shadowShaders;
        static inline std::array<std::unique_ptr<Shader>, _fillTypeCount> _glowShaders;
        static inline std::array<std::unique_ptr<Shader>, _fillTypeCount> _innerGlowShaders;
        static inline std::array<std::unique_ptr<Shader>, _colorFieldShapeCount> _colorFieldShaders;
        static inline std::array<std::unique_ptr<Shader>, _fillTypeCount> _textShaders;
        static inline std::array<std::unique_ptr<Shader>, _fillTypeCount> _svgMeshShaders;
        static inline std::array<std::unique_ptr<Shader>, _fillTypeCount> _svgMeshGlowShaders;
        static inline std::array<std::unique_ptr<Shader>, _fillTypeCount> _wireframeShaders;
        static inline std::array<std::unique_ptr<Shader>, _fillTypeCount> _wireframeGlowShaders;
        static inline std::unique_ptr<Shader> _shapeCut;
        static inline std::unique_ptr<Shader> _lineFill;
        static inline std::unique_ptr<Shader> _line3d;
        static inline std::unique_ptr<Shader> _line3dColorMap;
        static inline std::unique_ptr<Shader> _surface3d;
        static inline std::unique_ptr<Shader> _textureFill;
        static inline std::unique_ptr<Shader> _svgMaskSolidFill;
        static inline std::unique_ptr<Shader> _svgMaskLinearShift;
        static inline std::unique_ptr<Shader> _svgMaskRadialShift;
        static inline std::unique_ptr<Shader> _svgMaskConicShift;
        static inline std::unique_ptr<Shader> _yuvToRgb;
    };
}