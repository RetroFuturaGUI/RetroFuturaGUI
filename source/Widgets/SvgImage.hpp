#pragma once
#include "IWidget.hpp"
#include "Glow.hpp"
#include "Mesh.hpp"
#include "SvgTexture.hpp"
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief How an SvgImage draws its SVG. Fixed when it is created, so only that one is ever built
    enum class SvgDrawMode : u32
    {
        Raster, // rasterized by lunasvg into a picture at the size shown, again whenever that changes. Draws all lunasvg does.
        Mesh // drawn from its paths as triangles: sharp at any size and under perspective, a few KB instead of a picture. Leaves out with a warning what the meshes can't draw yet. Gradients by url(#), filters, masks, clip paths, patterns, embedded images, text and dashes
    };

    class SvgImage final : public IWidget
    {
    public:
        /// @brief Constructs an SvgImage widget that shows the SVG at SvgImagePath, drawn as drawMode says.
        SvgImage(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, GLFWwindow* parentWindow, std::string_view SvgImagePath, const SvgDrawMode drawMode = SvgDrawMode::Raster);
        SvgImage() = delete;
        SvgImage(const SvgImage&) = delete;
        SvgImage(SvgImage&&) = delete;
        auto operator =(const SvgImage&) = delete;
        auto operator =(SvgImage&&) = delete;
        ~SvgImage() = default;

        /// @brief Draws the SvgImage.
        void Draw() override;

        /// @brief Sizes the drawing to the widget as its image fit says.
        void FitGeometryToTexture();

        /// @brief Sets how the drawing fills the widget. Fit (the default) keeps its proportions and shows it whole, centered. Stretch
        ///        fills the widget exactly, whatever its proportions, such as a frame over a whole scene. Fill keeps its proportions and
        ///        covers the widget; unlike a background's image, the overhang isn't cut off
        void SetImageFit(const ImageFit fit);

        ImageFit GetImageFit() const;

        SvgDrawMode GetDrawMode() const;

        /// @brief Sets or replaces a color-effect override (solid/gradient) for a named SVG path. Drawn as meshes, a path's id
        ///        colors its fill and its stroke, as the rasterized mask does, and the id with _stroke appended its stroke alone.
        ///        A group's id colors nothing there
        void SetPathFill(std::string_view name, const SvgPathFill& fill);

        /// @brief Clears a named path's color override, reverting it to its authored SVG color. Drawn as meshes, the id with
        ///        _stroke appended clears only the stroke
        void ClearPathFill(std::string_view name);

        /// @brief Returns every named (id-bearing) path/shape discovered in the SVG. Drawn as meshes, the bounds take in the
        ///        curves' control points
        const std::vector<SvgPathInfo>& GetNamedPaths() const;

        /// @brief Returns the glow around the drawing, hidden until GetGlow().Show(true): full at the edge of its shapes, all of
        ///        them taken together, and fading out over its width, drawn under them. Drawn as meshes only, a rasterized
        ///        drawing shows none yet. No flavor reaches it yet
        Glow& GetGlow();

        /// @brief Returns the glow around the drawing
        const Glow& GetGlow() const;

    protected:
        /// @brief Sets the size of the SvgImage quad.
        void applySize(const glm::vec3& size) override;

        /// @brief Sets the world position of the SvgImage.
        void applyPosition(const glm::vec3& position) override;

    private:
        /// @brief Rasterizes the drawing again when the size it is shown at changed, so it stays sharp however it is stretched or
        ///        enlarged. Called while drawing, since uploading the picture needs the window's context.
        void rasterizeAtShownSize();

        /// @brief Builds the meshes for the size shown, the first time and again once that is more than _meshRebuildFactor
        ///        larger or smaller than the size they were built for: larger, curves would show their straight pieces.
        ///        smaller, the bands that smooth the edges would be narrower than a pixel. Called while drawing, since
        ///        uploading needs the window's context
        void buildMeshesAtShownSize();

        /// @brief Builds the glow's band for the size the meshes were built for and the glow's width, again once either changed.
        ///        Called while drawing, since uploading needs the window's context
        void buildGlowAtShownSize();

        /// @brief Draws the meshes with the depth test off, since they lie in one plane, as SvgTexture's layers do. The glow first,
        ///        so it lies under them
        void drawMeshes();

        /// @brief Draws the glow's band at the glow's width shown now
        void drawGlow(const glm::mat4& position, const glm::mat4& scaling);

        /// @brief Sets or, with nothing, clears the fill of the meshes the path name stands for, built or not
        void setMeshFill(std::string_view name, const std::optional<SvgPathFill>& fill);

        /// @brief The names of the meshes a path name stands for: a shape's fill and stroke by its id, its stroke alone by
        ///        the id with _stroke appended
        std::vector<std::string> meshNamesOf(std::string_view name) const;

        /// @brief Lists the drawing's named shapes with their bounds, for GetNamedPaths
        void collectNamedPaths();

        static constexpr i32 _maxRasterSide { 8192 }; //pixels per side, so a huge widget doesn't ask for a huge picture.
        static constexpr f32 _meshRebuildFactor { 2.0f };
        glm::vec2 _quadSize { 1.0f };
        f32 _drawingAspectRatio { 0.0f };
        ImageFit _imageFit { ImageFit::Fit };
        SvgDrawMode _drawMode { SvgDrawMode::Raster };
        std::unique_ptr<SvgTexture> _svgTexture; //Raster only.
        std::optional<SvgDrawing> _drawing {}; //Mesh only, kept to build the meshes again at another size
        std::vector<Mesh> _meshes {};
        f32 _meshScale { 0.0f }; //the screen pixels per drawing pixel the meshes were built for. 0 before they are
        std::unordered_map<std::string, SvgPathFill> _meshFills {}; //by mesh name, given to the meshes whenever they are built
        std::vector<SvgPathInfo> _namedPaths {}; //Mesh only
        Glow _glow {};
        std::optional<Mesh> _glowMesh {}; //Mesh only, built while the glow is shown
        f32
            _glowMeshScale { 0.0f }, //the screen pixels per drawing pixel the glow's band was built for. 0 before it is
            _glowMeshWidth { 0.0f }; //the glow's width in screen pixels it was built for
    };
}