#pragma once
#include "IncludeHelper.hpp"
#include "ContextObjects.hpp"
#include "FillStyle.hpp"
#include "Shader.hpp"
#include "Projection.hpp"
#include "Vector2.hpp"
#include "Vector3.hpp"
#include "Vector4.hpp"
#include "Matrix4.hpp"
#include <memory>
#include <span>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief The corners cut off straight instead of rounded, as a mask: SetCutCorners(CutCorners::TopLeft | CutCorners::BottomRight).
    ///        A cut corner takes its corner radius as the length cut off along each edge; a corner with a radius of 0 stays square
    enum class CutCorners : u32
    {
        None = 0,
        TopLeft = 1,
        TopRight = 1 << 1,
        BottomRight = 1 << 2,
        BottomLeft = 1 << 3,
        All = TopLeft | TopRight | BottomRight | BottomLeft
    };

    constexpr CutCorners operator |(const CutCorners left, const CutCorners right)
    {
        return static_cast<CutCorners>(static_cast<u32>(left) | static_cast<u32>(right));
    }

    constexpr bool HasCutCorner(const CutCorners corners, const CutCorners corner)
    {
        return 0 != (static_cast<u32>(corners) & static_cast<u32>(corner));
    }

    /// @brief The base of every rectangle: its size, position, rotation and corners, and the quad all rectangles share. The
    ///        fill, the glass and the raster come from FillStyle, and Plane and Frame make them public.
    class IRectangle : public FillStyle
    {
    public:
        /// @brief Constructs a rectangle that draws using the given projection.
        IRectangle(Projection* projection);
        virtual ~IRectangle();
        IRectangle(const IRectangle&) = delete;
        IRectangle(IRectangle&&) = delete;
        auto operator=(const IRectangle&) = delete;
        auto operator=(IRectangle&&) = delete;

        /// @brief Draws the rectangle.
        virtual void Draw() = 0;

        /// @brief Sets the size of the rectangle.
        void SetSize(const Vector2& size);

        /// @brief Sets the world position of the rectangle.
        void SetPosition(const Vector3& position);

        /// @brief Sets the rotation of the rectangle.
        void SetRotation(const Vector3& rotation);

        /// @brief Returns the current size of the rectangle.
        const Vector2& GetSize() const;

        /// @brief Returns the current world position of the rectangle.
        const Vector3& GetPosition() const;

        /// @brief Returns the current world rotation of the rectangle.
        const Vector3& GetRotation() const;

        /// @brief Returns the projection the rectangle draws with.
        Projection& GetProjection() const;

    protected:
        /// @brief Sets the per-corner rounding radii. Any radius above 0 rounds the corners. With transition settings the
        ///        corners move to them over the corner radii transition. Public on Plane and Frame.
        void SetCornerRadii(const Vector4& radii);
        const Vector4& GetCornerRadii() const;

        /// @brief Returns the corner radii drawn now. On the way to GetCornerRadii while a transition runs. Public on Plane and Frame
        const Vector4& GetShownCornerRadii() const;

        /// @brief Sets which corners are cut off straight instead of rounded, by their corner radius. Switches at once, while the
        ///        radii themselves may still be moving. Public on Plane and Frame
        void SetCutCorners(const CutCorners corners);
        CutCorners GetCutCorners() const;

        /// @brief Sets the angle in degrees the side edges lean by, which makes the rectangle a parallelogram: above 0 the top moves
        ///        right and the bottom left, while the top and bottom edges stay level. Everything drawn in the rectangle leans
        ///        with it. Public on Plane and Frame
        void SetSkew(const f32 degrees);
        f32 GetSkew() const;

        /// @brief Returns the lowest alpha among the colors it draws with, 0 without colors. What a glow under its faded edge counts on it hiding
        f32 GetLowestAlpha() const;

        /// @brief Leaves out the stretches of the edges a border lying over the rectangle has gaps in, as deep as the border is
        ///        wide, so what lies behind shows through the gaps as it does through the border. Takes the gaps as a Frame packs
        ///        them (Frame::GetPackedBorderGaps), the first 8 of them; none, or a depth of 0, cut nothing. Public on Plane and
        ///        InnerGlowRectangle.
        void SetEdgeCutouts(std::span<const Vector4> packedGaps, const f32 depth);

        /// @brief Uploads the projection, the three matrices, the skew, the size in pixels, and the corner radii shown now when
        ///        the corners are rounded.
        void uploadTransform(Shader& shader);

        /// @brief Uploads the edge cutouts, none when there are none, so a shader shared with other rectangles cuts only this one.
        void uploadEdgeCutouts(Shader& shader) const;

        /// @brief Draws the shared quad with the shader in use.
        static void drawQuad();

#if defined(RFG_RENDERER_LIBOGC)
        /// @brief Draws a shape at the rectangle's place, with its corner radii shown now, its cut corners and its skew
        /// @param size The shape's size. An effect's is its caster's, which it reaches out of
        /// @param borderWidth 0: the whole shape, else its border
        /// @param fade Makes it the caster's shadow or glow. By default its edges are drawn as they are
        /// @param gaps What is left out of it
        void drawShape(const Vector2& size, const f32 borderWidth, const GxFade& fade, const GxFill& fill, const GxGaps& gaps);
#endif

        /// @brief Draws the shared quad as an effect lying on its caster (a shadow, a glow). Without writing depth, and pulled
        ///        toward the eye by about a pixel's depth, so it neither covers nor loses to its caster when tilted
        static void drawEffectQuad();

    //Geometry
        Projection& _projection;
        Matrix4
            _scalingMatrix {},
            _translationMatrix {},
            _rotationMatrix {};
        Vector2 _scale { 0.01f };
        Vector3
            _position { 0.0f },
            _rotation { 0.0f };
        CutCorners _cutCorners { CutCorners::None };
        f32 _skew { 0.0f };
        Vector4 _cornerRadii { 0.0f };

    //Edge cutouts
        static constexpr uSize _maxEdgeCutoutCount { 8 }; //as MAX_EDGE_CUTOUTS in EdgeCutout.glsl.
        std::vector<Vector4> _edgeCutouts {};
        f32 _edgeCutoutDepth { 0.0f };

    private:
    //Corner radii transition
        Vector4
            _fromCornerRadii { 0.0f },
            _shownCornerRadii { 0.0f };
        std::chrono::steady_clock::time_point _cornerRadiiTransitionStart {};
        bool
            _hasShownCornerRadii { false }, //radii given before the first draw show at once
            _isCornerRadiiTransitionRunning { false };

        /// @brief Moves the shown radii on to where the running transition is now, and ends it once it has arrived.
        void updateShownCornerRadii();

        /// @brief Switches the rounded corners on or off in the shader.
        void setRoundedCornersFeature(const bool rounded);

        /// @brief Whether any of the radii is above 0.
        static bool isRounded(const Vector4& radii);

    //The quad every rectangle draws, made with the first rectangle and deleted with the last
        static constexpr f32 _quadVertices[3 * 4] =
        {
            -0.5f, -0.5f, 0.0f,
             0.5f, -0.5f, 0.0f,
             0.5f,  0.5f, 0.0f,
            -0.5f,  0.5f, 0.0f
        };

        static constexpr u32 _quadIndices[3 * 2] =
        {
            0, 1, 2,
            2, 3, 0
        };

        static inline u32
            _quadVbo { 0 },
            _quadEbo { 0 };
        static inline std::unique_ptr<VertexArray> _quadVertexArray { nullptr }; //one VAO per context, over the same buffers
        static inline uSize _rectangleCount { 0 };

        static void createQuad();
        static void deleteQuad();
    };
}
