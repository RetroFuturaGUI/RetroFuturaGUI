#pragma once
#include "IncludeHelper.hpp"
#include "ColorMap.hpp"
#include "ContextObjects.hpp"
#include "Displacement.hpp"
#include "GridLines.hpp"
#include "I3dGraph.hpp"
#include "Polyline3d.hpp"
#include "ValueGrid.hpp"
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief Draws a grid of heights as a surface through a GraphHolder's box, each point colored by its height (GetColorMap()),
    ///        with lines along the grid's rows and columns on request (GetGridLines())
    class Surface3dGraph final : public I3dGraph
    {
    public:
        /// @brief Constructs a Surface3dGraph with non-owning data. Data must be updated externally, and must remain valid for the
        ///        lifetime of the graph or be replaced by an empty span
        Surface3dGraph(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        Surface3dGraph() = delete;
        Surface3dGraph(const Surface3dGraph&) = delete;
        Surface3dGraph(Surface3dGraph&&) = delete;
        ~Surface3dGraph() override;
        auto operator =(const Surface3dGraph&) = delete;
        auto operator =(Surface3dGraph&&) = delete;

        void Draw() override;

        /// @brief Binds the heights, in the Y axis' values, row by row with columnCount to a row. The columns run along the X
        ///        axis and the rows along the Z axis, evenly over SetGridRange. They aren't copied but read every frame, so they
        ///        may change in place. Fewer than two rows or columns draw nothing; heights after the last full row are left out
        void SetData(std::span<const f32> heights, const uSize columnCount);

        /// @brief Binds the heights of a grid, its values and its row's length together as SetData(heights, columnCount)
        ///        does. An audio's frequency history (AudioPlayback::GetFrequencyHistory) for one
        void SetData(const ValueGrid& grid);

        /// @brief Returns how many heights a row of the bound data holds
        uSize GetColumnCount() const;

        /// @brief Returns how many full rows the bound data holds
        uSize GetRowCount() const;

        /// @brief Sets the values the grid spans: on the X axis from its first column to its last, on the Z axis from its first
        ///        row to its last. -1 to 1 on both by default
        /// @bechaml name XRange
        /// @bechaml group XRange ZRange
        void SetGridRange(const glm::vec2& xRange, const glm::vec2& zRange);

        /// @brief Returns the values the grid spans on the X axis, from its first column to its last
        const glm::vec2& GetXRange() const;

        /// @brief Returns the values the grid spans on the Z axis, from its first row to its last
        const glm::vec2& GetZRange() const;

        /// @brief Fixes the heights the color map's first and last colors stand for, x and y. Without it they follow the data's
        ///        lowest and highest height. Heights beyond the range take the end colors
        void SetColorRange(const glm::vec2& range);

        /// @brief Has the color map follow the data's lowest and highest height again (default)
        void FollowDataColorRange();

        /// @brief Returns the heights the color map's first and last colors stand for now
        glm::vec2 GetColorRange() const;

        /// @brief Returns the colors the heights take, from the lowest's to the highest's
        ColorMap& GetColorMap();

        /// @brief Returns the colors the heights take
        const ColorMap& GetColorMap() const;

        /// @brief Returns the lines along the grid's rows and columns, hidden until GetGridLines().Show(true)
        GridLines& GetGridLines();

        /// @brief Returns the lines along the grid's rows and columns
        const GridLines& GetGridLines() const;

        /// @brief Returns what raises the surface by bound values as it is laid out, such as an audio's frequency history. Each
        ///        point by the values at its place across the surface. The colors follow the raised heights
        Displacement& GetDisplacement();

        /// @brief Returns what raises the surface by bound values.
        const Displacement& GetDisplacement() const;

    private:
        /// @brief A point of the mesh. Where it lies in the box's layout, and its height for the color map
        struct SurfaceVertex
        {
            glm::vec3 _Position { 0.0f };
            f32 _Height { 0.0f };
        };

        void setupMesh();

        /// @brief Places every point of the grid in the box from the data, and the data's lowest and highest height. The data
        ///        isn't owned and may change in place, so this runs every frame
        void updateMesh();

        /// @brief Hands the GPU the triangles between the points, when the grid's size changed
        void updateTriangles(const uSize rowCount, const uSize columnCount);

        void drawSurface();
        void drawGridLines();

        /// @brief Draws one grid line through the mesh's points from first, step apart, count of them
        void drawGridLine(Polyline3d& line, const uSize first, const uSize step, const uSize count, const glm::vec4& color, const f32 width);

        std::span<const f32> _heights {};
        glm::vec2
            _xRange { -1.0f, 1.0f },
            _zRange { -1.0f, 1.0f },
            _dataRange { 0.0f }; //the lowest and highest height last drawn
        std::optional<glm::vec2> _fixedColorRange {};
        uSize
            _columnCount { 0 },
            _meshRowCount { 0 }, //the grid the triangles were made for
            _meshColumnCount { 0 },
            _indexCount { 0 },
            _bufferVertexCount { 0 };
        std::vector<SurfaceVertex> _vertices {};
        std::vector<glm::vec3> _linePoints {}; //one grid line's points, gathered from the mesh's
        u32
            _vbo { 0 },
            _ebo { 0 };
        std::unique_ptr<VertexArray> _vertexArray { nullptr }; //one VAO per context that draws the surface, over the same buffers
        std::vector<std::unique_ptr<Polyline3d>> _gridPolylines {}; //the rows' first, then the columns'
        ColorMap _colorMap {};
        GridLines _gridLines {};
        Displacement _displacement {};
    };
}