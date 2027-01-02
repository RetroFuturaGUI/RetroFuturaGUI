#pragma once
#include "FontManager.hpp"
#include "TextLayout.hpp"
#include "DoubleEncodedString.hpp"
#include "FillStyle.hpp"
#include "FogStyle.hpp"
#include "TextOutline.hpp"
#include "GlyphJitter.hpp"
#include "GlyphPulse.hpp"
#include "DropShadow.hpp"
#include "Glow.hpp"
#include "InnerGlow.hpp"
#include "IncludeHelper.hpp"
#include "Projection.hpp"
#include "Vector2.hpp"
#include "Vector3.hpp"
#include "Vector4.hpp"
#include "Matrix4.hpp"
#include "ContextObjects.hpp"
#include <array>
#include <memory>
#include <string>
#include <vector>
#include "GlApi.hpp"
#include <chrono>
#include <span>

namespace RetroFuturaGUI
{
    /// @brief Which way an arrow key moves the caret
    enum class CaretMove : u32
    {
        Left,
        Right,
        Up,
        Down
    };

    /// @brief A box of selected text in world space, one per stretch that is selected without a break on its line
    struct TextSelectionArea
    {
        Vector2 _Center { 0.0f },
            _Size { 0.0f };
    };

    struct GlyphDraw
    {
        u32 _TextureID { 0 };
        i32 _VertexStart { 0 },
            _VertexCount { 0 };
        bool _IsColor { false }; // color glyphs, drawn in their own colors
    };

    /// @brief Text shaped, laid out and drawn. The setters only note what changed. The text is shaped and its glyphs are laid
    ///        out once, the next time it is drawn or measured, however many setters were called before
    class Text : public FillStyle, public FogStyle
    {
    public:
        /// @brief Constructs a Text object that renders using the given projection
        Text(Projection* projection);
        Text() = delete;
        virtual ~Text();

        /// @brief Draws the text.
        void Draw();

        /// @brief Sets the font family, size and style used to render the text, loading it if necessary
        void SetFontFamily(std::string_view fontFamily, const f32 size, const FontSizeUnit sizeUnit, PlatformBridge::Fonts::Slant slant, PlatformBridge::Fonts::Weight weight);

        /// @brief Returns the font size in the given unit
        f32 GetFontSize(const FontSizeUnit sizeUnit) const;

        /// @brief Sets the horizontal alignment of the text within its parent
        void SetTextAlignment(TextAlignment textAlignment);

        /// @brief Returns the horizontal alignment of the text within its parent
        TextAlignment GetTextAlignment() const;

        /// @brief Sets the glyph size
        void SetSize(const Vector2& glyphSize);

        /// @brief Sets the world position of the text
        void SetPosition(const Vector3& position);

        /// @brief Sets the rotation of the text
        void SetRotation(const Vector3& rotation);

    //Fill, glass and raster, from FillStyle, and fog, from FogStyle. White until colors are set
        using FillStyle::SetColors;
        using FillStyle::SetFillType;
        using FillStyle::SetGradientOffset;
        using FillStyle::SetGradientAnimationSpeed;
        using FillStyle::SetGradientDegree;
        using FillStyle::SetGradientRotationSpeed;
        using FillStyle::GetGradientOffset;
        using FillStyle::GetGradientDegree;
        using FillStyle::GetGradientAnimationSpeed;
        using FillStyle::GetGradientRotationSpeed;
        using FillStyle::SetWindowBackgroundImageTextureID;
        using FillStyle::SetGlassNoise;
        using FillStyle::SetBackgroundImageTextureID;
        using FillStyle::SetBackgroundImagePadding;
        using FillStyle::SetBackgroundImageFit;
        using FillStyle::SetMaskTextureID;
        using FillStyle::SetMaskMode;
        using FillStyle::SetMaskFit;
        using FillStyle::SetRasterPattern;
        using FillStyle::SetPrimaryRasterColor;
        using FillStyle::SetSecondaryRasterColor;
        using FillStyle::SetRasterSpacing;
        using FillStyle::SetRasterDegree;
        using FillStyle::SetPrimaryRasterWidthTransfer;
        using FillStyle::SetDotTransparencyTransfer;
        using FillStyle::SetRasterAnimationSpeed;
        using FogStyle::SetFogAlpha;
        using FogStyle::SetFogSpeed;
        using FogStyle::SetFogDensity;
        using FogStyle::SetFogClearing;
        using FogStyle::SetFogNoise;

        /// @brief Sets the size of the parent widget, used for alignment
        void SetParentSize(const Vector2 size);

        /// @brief Sets the padding applied around the text when aligning
        void SetTextPadding(const f32 padding);

        /// @brief Sets the room added between letters along a line, in pixels; below 0 moves them closer. It goes between
        ///        clusters, so marks stay on their letters, and none follows a line's last letter
        void SetLetterSpacing(const f32 pixels);

        /// @brief Returns the room added between letters along a line, in pixels
        f32 GetLetterSpacing() const;

        /// @brief Sets the text content from a UTF-8 encoded string
        void SetTextUTF8(std::string_view text);

        /// @brief Sets the text content from a UTF-32 encoded string
        void SetTextUTF32(std::u32string_view text);

        /// @brief Sets the horizontal scroll offset, used when the text overflows its parent
        void SetScrollOffset(const f32 offset);

        /// @brief Returns the current horizontal scroll offset
        f32 GetScrollOffset() const;

        /// @brief Scrolls a text of several lines across its lines, in pixels. A horizontal text upward, so the lines below
        ///        come in, a vertical one toward its later columns. Placing the text holds it between 0 and GetMaxLineScroll
        void SetLineScrollOffset(const f32 offset);

        /// @brief Returns how far the text is scrolled across its lines, in pixels
        f32 GetLineScrollOffset() const;

        /// @brief Returns how far the lines reach past the parent's box, inside its padding: the most SetLineScrollOffset scrolls.
        ///        0 while every line fits
        f32 GetMaxLineScroll() const;

        /// @brief Moves the text along its flow on its own, in pixels per second. A horizontal text to the left, a vertical one
        ///        upward, and the other way round for a negative speed. It starts where its alignment places it, and once it has
        ///        wholly left the parent's box on one side it comes back in on the other. 0 (the default) stops it and puts it
        ///        back in place. Independent of SetScrollOffset, which shifts the text by hand
        void SetScrollSpeed(const f32 pixelsPerSecond);

        /// @brief Returns how fast the text moves along its flow on its own, in pixels per second
        f32 GetScrollSpeed() const;

        /// @brief Sets whether a scrolling text repeats. Tt is drawn again behind itself along the flow, SetScrollRepeatGap
        ///        after its end, so the box never runs empty. Off by default. It leaves the box wholly before it comes back
        void EnableScrollRepeat(const bool enable);

        /// @brief Returns whether a scrolling text repeats behind itself.
        bool IsScrollRepeatEnabled() const;

        /// @brief Sets the room, in pixels, between the end of a repeating text and the start of its next repeat. 0 by default.
        ///        A negative value counts as 0.
        void SetScrollRepeatGap(const f32 gap);

        /// @brief Returns the room between the end of a repeating text and the start of its next repeat, in pixels
        f32 GetScrollRepeatGap() const;

        /// @brief Sets whether a text with a scroll speed scrolls only while it is longer along its flow than the parent's box
        ///        holds inside the padding. While it fits, it stands where its alignment places it. Off by default
        void EnableScrollWhenCut(const bool enable);

        /// @brief Returns whether the text scrolls only while it doesn't fit.
        bool IsScrollWhenCutEnabled() const;

        /// @brief Returns the glyph size. The font size in pixels, unless SetSize scaled the glyphs
        f32 GetGlyphSize() const;

        /// @brief Returns one line's height from the font's lowest descender to its highest ascender, without the gap between lines
        f32 GetHeight() const;

        /// @brief Returns the width of the rendered text span
        f32 GetWidth() const;

        /// @brief Returns the height of the rendered text span, line spacing included (covering ascenders and decenders)
        f32 GetSpanHeight() const;

        /// @brief Returns the padding
        f32 GetPadding() const;

        /// @brief Returns the world position of the given glyph boundary, useful for placing a caret
        /// @param boundary The glyph boundary index
        /// @param caretSize The width to offset by so the caret sits on the correct side of the boundary
        /// @return The world position of the boundary
        Vector3 GetBoundaryPosition(const uSize boundary, const f32 caretSize) const;

        /// @brief Returns the glyph boundary closest to the given world position: the line under its Y first, then the closest X on that line
        uSize GetBoundaryAtPosition(const Vector2& worldPosition) const;
        uSize GetBoundaryAtPosition(const f32 worldX) const;

        /// @brief Returns the glyph boundary on the given line closest to the given world X, or the end of the text if there is no such line
        uSize GetBoundaryOnLine(const uSize line, const f32 worldX) const;

        /// @brief Returns the text content as a UTF-8 encoded string
        const std::string& GetTextUTF8() const;

        /// @brief Returns the text content as a UTF-32 encoded string
        const std::u32string& GetTextUTF32() const;

        /// @brief Returns the number of glyphs in the text
        uSize GetGlyphCount() const;

        /// @brief Returns whether the text's font can show a character
        bool HasCharacter(const char32_t character) const;

        /// @brief Converts a glyph index to its corresponding byte position within the UTF-8 string
        /// @return The UTF-8 byte position
        uSize GetUtf8Position(uSize const glyphPosition) const;

        /// @brief Sets where the text sits along its parent's height: centered on the position (default), its first line just below
        ///        the parent's top edge, as for multiline text, or its last line just above the bottom edge
        void SetAnchor(const TextAnchor anchor);

        /// @brief Returns the line the given glyph boundary sits on, 0 being the first
        uSize GetBoundaryLine(const uSize boundary) const;

        /// @brief Returns the last glyph boundary of the given line the one right before its '\n'
        uSize GetLineLastBoundary(const uSize line) const;

        /// @brief Returns the distance from one baseline to the next
        f32 GetLineHeight() const;

        /// @brief Returns the boundary an arrow key moves the caret to. On a line, Left and Right go to the nearest boundary that
        ///        way as the glyphs are drawn, so right-to-left text is walked the way it reads, and on past the line's end in
        ///        its reading direction; Up and Down go to the closest boundary on the line above or below, or to the text's
        ///        start and end. In columns, Up and Down step along the column, Left and Right go to the next column that way.
        uSize GetBoundaryBeside(const uSize boundary, const CaretMove move) const;

        /// @brief Returns the boxes covering the characters from one boundary to another, in world space: one per stretch
        ///        drawn without a break, as mixed left-to-right and right-to-left text splits a selection on its line. A
        ///        selected line break shows as a narrow box at its line's end.
        /// @param caretSize As in GetBoundaryPosition, which the boxes line up with.
        std::vector<TextSelectionArea> GetSelectionAreas(const uSize first, const uSize last, const f32 caretSize) const;

        /// @brief Sets how far the outline reaches out from every glyph, in pixels. 0, the default, draws no outline
        void SetOutlineWidth(const f32 width);

        /// @brief Returns how far the outline reaches out from every glyph, in pixels
        f32 GetOutlineWidth() const;

        /// @brief Returns the outline's style: its colors, fill, raster and image, set like the text's own
        TextOutline& GetOutline();

        /// @brief Returns the drop shadow. GetDropShadow().Show(true). Cast by the glyphs and their outline, drawn behind both
        DropShadow& GetDropShadow();
        const DropShadow& GetDropShadow() const;

        /// @brief Returns the glow: GetGlow().Show(true). Around the glyphs and their outline, between them and the drop shadow
        Glow& GetGlow();
        const Glow& GetGlow() const;

        /// @brief Returns the inner glow: GetInnerGlow().Show(true). Inside the glyphs, fading in from their edges, drawn over
        ///        them. Set off with SetDistance in a dark color, it is an inner shadow
        InnerGlow& GetInnerGlow();
        const InnerGlow& GetInnerGlow() const;

        /// @brief Sets how the lines run: horizontally (default), or as columns. Each '\n' starts the next column. Columns are placed by their top edge: centered on the position, or at the parent's top or bottom with SetAnchor.
        void SetTextFlow(const TextFlow textFlow);

        /// @brief Returns how the lines run
        TextFlow GetTextFlow() const;

        /// @brief Sets whether a line too wide for the parent breaks onto the next: after its last space that fits, or inside a
        ///        word longer than the whole line. Off by default; lines running across only
        void EnableWordWrap(const bool enable);

        /// @brief Returns whether lines too wide for the parent break onto the next
        bool IsWordWrapEnabled() const;

        /// @brief Sets how far color glyphs (emoji) take on the fill's color, from 0, their own colors (the default), to 1, the
        ///        fill's. The raster, fog, glass and mask apply to them either way; the text's image doesn't, as it would hide them
        void SetColorGlyphTint(const f32 tint);

        /// @brief Returns how far color glyphs take on the fill's color.
        f32 GetColorGlyphTint() const;

        /// @brief Sets what the mask (SetMaskTextureID) is laid over: the whole text, the default, or each line, so a
        ///        chrome mask shades every line of a multiline text as it would a one-line logo. The outline's mask follows
        void SetMaskSpan(const MaskSpan maskSpan);

        /// @brief Returns what the mask is laid over.
        MaskSpan GetMaskSpan() const;

        /// @brief Sets how the glyphs jitter. Each moves, scales and turns around its middle by itself, taking a new pose every
        ///        interval. Off while no mode is set, the default. A change takes effect at the next pose; one set while the
        ///        glyphs rest starts at once
        void SetGlyphJitter(const GlyphJitter& jitter);

        /// @brief Returns how the glyphs jitter, as last set
        const GlyphJitter& GetGlyphJitter() const;

        /// @brief Returns the glyph pulse, which changes each glyph by a bound value: GetGlyphPulse().SetData(values)
        GlyphPulse& GetGlyphPulse();
        const GlyphPulse& GetGlyphPulse() const;

    private:
        /// @brief Quads of glyphs on their pages, batched by page, with the buffer and the vertex arrays drawing them
        struct GlyphMesh
        {
            std::vector<f32> _Vertices {}; // x, y, u, v, the middle of the glyph's line across it, its cluster's middle (x, y) and its cluster's index, per vertex
            static constexpr uSize _FloatsPerVertex { 8 };
            std::vector<GlyphDraw> _Draws {};
            u32 _Vbo { 0 };
            std::unique_ptr<VertexArray> _VertexArray { nullptr }; //one VAO per context that draws the text, over the same buffer
            bool _IsChanged { false };
        };

        /// @brief An effect's glyphs at its values before a change, fading out while the glyphs at the new values fade in
        struct EffectFade
        {
            GlyphMesh _Mesh {};
            f32 _Width { 0.0f }; // the blur or width they were rendered at
            Vector2 _Offset { 0.0f }; // and the inner glow's offset
            f32 _Progress { 0.0f }; // how far the new glyphs had faded in when last drawn
            bool _IsShown { false };
        };

        /// @brief Where a line sits in the text. A wrapped line ends without a '\n', so its end is the next line's first boundary.
        struct LineRange
        {
            uSize
                _Start { 0 },
                _Length { 0 };
            bool _IsWrapped { false };
        };

        void updateMesh();
        void alignPosition();

        /// @brief Moves the scroll on by the time since the last draw, while the text scrolls
        void advanceScroll();

        /// @brief Whether the text scrolls now: a scroll speed is set and, with EnableScrollWhenCut, the text doesn't fit
        bool isScrolling() const;

        /// @brief Draws the glyphs at the size the text shows. Under perspective, a text nearer the eye than the screen plane
        ///        shows larger than its font size, and glyphs drawn at the font size would be stretched soft
        void followShownSize();

        /// @brief Moves a point to the closest whole pixel of the screen when the text shows glyphs of a bitmap font. They're
        ///        drawn unsmoothed, so half a pixel off would lose a row or column of them. Other text keeps its exact place.
        Vector2 snapToPixels(const Vector2& point) const;

        /// @brief Wraps the scroll distance into the stretch from entering the parent's box to having left it, and moves the
        ///        aligned position by it along the flow. Called by alignPosition, before the hand-set scroll offset
        void applyScroll();

        /// @brief How far the lines reach past the parent's box across them, from the span as last laid out
        f32 maxLineScroll() const;

        /// @brief Where the text lies along its flow and the edges it scrolls through, measured from where the flow starts.
        ///        Rightward from a horizontal text's left edge, downward from a vertical text's top edge
        struct ScrollAxis
        {
            f32
                _Start { 0.0f },
                _Length { 0.0f },
                _NearEdge { 0.0f },
                _FarEdge { 0.0f },
                _Reach { 0.0f }; //how far the outline, the glow and the shadow reach past the glyphs
        };

        /// @brief Returns where the text lies now along its flow, and the clip box's edges it scrolls through
        ScrollAxis getScrollAxis() const;

        /// @brief Returns the distance from one repeat of a scrolling text to the next. Its length along the flow and the gap
        f32 getScrollPeriod() const;

        /// @brief Returns the first and the last repeat, counted from the text itself, that reach into the clip box. Just the
        ///        text itself while it doesn't repeat
        IntVector2 getScrollCopies() const;

        /// @brief Places the text the given number of repeats further along its flow from where it was laid out
        void placeScrollCopy(const Vector2& laidOutPosition, const i32 copy);

        /// @brief Returns the box the text is cut off at, in window coordinates (left, bottom, right, top). The parent's box,
        ///        while it scrolls brought in by the padding at the edges it runs through, so it stays clear of a border there
        Vector4 getClipBox() const;
        void calculateTextSpan();

        /// @brief Brings the layout up to date with what the setters changed. Shapes the lines, places the text and builds
        ///        the glyphs' mesh, each only if something it depends on changed
        void layOut();

        /// @brief layOut for the getters, which measure the text as it will be drawn
        void ensureLayout() const;

        /// @brief Turns the text around the middle of its span, by the rotation set
        void updateRotationMatrix();

        /// @brief Shapes one line running across: split into runs of one direction by the bidirectional algorithm, each
        ///        shaped its way and laid out in the order they're drawn, the clusters counted from the line's start
        /// @param isRightToLeft Set to whether the line reads right to left, from its first strong character
        void shapeLine(std::u32string_view line, std::vector<PlacedGlyph>* glyphs, bool* isRightToLeft) const;

        /// @brief Gives each glyph the letter spacing that the next glyph starts another cluster after.
        void spaceClusters(std::vector<PlacedGlyph>& glyphs) const;

        /// @brief Splits one line of the text (up to a '\n') into the lines it wraps into, appending each one's range.
        void wrapLine(const uSize start, const uSize length, const f32 width, const f32 scale);

        /// @brief Keeps one laid-out line: its range in the text, its glyphs, its direction and how far it reaches.
        void addLine(const LineRange& range, std::vector<PlacedGlyph> glyphs, const bool isRightToLeft, const f32 scale);

        /// @brief How far a line's glyphs reach across: to the last one's ink, past a trailing space unless the line wrapped.
        f32 measureLine(const std::vector<PlacedGlyph>& glyphs, const f32 scale, const bool isWrapped) const;

        /// @brief The width lines wrap at: the parent's, less the padding.
        f32 getWrapWidth() const;
        static void initMesh(GlyphMesh* mesh);

        /// @brief Adds a glyph's quad at the pen (its baseline origin), starting a new batch when its page differs
        /// @param lineCenter The middle of the glyph's line across it (y for a line, x for a column), which a mask per line is laid by
        /// @param cluster The middle of the glyph's cluster, which the jitter scales and turns it around, and the cluster's
        ///        index in the text, which picks its poses
        void appendGlyphQuad(const Glyph& glyph, const Vector2& pen, const f32 scale, const f32 lineCenter, const Vector3& cluster, GlyphMesh* mesh) const;

        /// @brief The box a glyph's quad covers at the pen: left, bottom, right, top
        static Vector4 getGlyphBox(const Glyph& glyph, const Vector2& pen, const f32 scale);

        /// @brief Per character of a line, the middle of the box the glyphs of the cluster it starts cover; 0 where it starts
        ///        none, or a cluster without ink
        std::vector<Vector2> getClusterMiddles(const uSize line, const f32 scale) const;

        /// @brief Moves the jitter on to the pose due by now. She next one once its interval has passed, at once when the
        ///        glyphs were at rest. Called once per draw
        void advanceGlyphJitter();

        /// @brief Reads the glyph pulse's values for this draw and finds the character that takes the last one
        void readGlyphPulse();

        /// @brief Uploads the glyph pulse's values and how far they move a glyph. The colors stay as they are until a layer
        ///        uploads the peak color or the glow amount itself
        void uploadGlyphPulse(Shader& shader) const;

        /// @brief Uploads the poses the jitter glides from and shows, and how far the glide has come
        void uploadGlyphJitter(Shader& shader) const;

        /// @brief Whether a jitter's settings move the glyphs at all
        static bool isJittering(const GlyphJitter& jitter);

        /// @brief How far a jitter's settings move the glyphs along X and Y, in pixels, and scale them along X and Y, as fractions
        static Vector4 getJitterRanges(const GlyphJitter& jitter);

        /// @brief How far a jitter's settings turn the glyphs, in radians, and 1 when they scale X and Y individually
        static Vector2 getJitterTurn(const GlyphJitter& jitter);

        /// @brief The middle of a line across it: halfway between its lowest and highest glyph, or a column's middle.
        f32 getLineCenter(const uSize line) const;

        /// @brief Where a line starts across the text, as the alignment sets it: centered, or as far in as it leaves room so it
        ///        ends at the text's right edge, or at its left edge; a right-to-left line aligned left still ends at the right
        ///        edge, where it starts reading
        f32 getLineStart(const uSize line) const;

        /// @brief Uses the shader and uploads where the text is and the span its fill runs across
        void uploadPlacement(Shader& shader, const Matrix4& translation) const;
        static void drawMesh(Shader& shader, GlyphMesh* mesh);

        /// @brief Draws the shadow, the glow, the outline, the glyphs and the inner glow where the text is placed now, then
        ///        writes their depth
        void drawLayers();
        void drawGlyphs();

        /// @brief Writes the depth of the glyphs and the outline, which draw without writing it
        void writeDepth();
        void drawOutline();
        void drawShadow();
        void drawGlow();
        void drawInnerGlow();

        /// @brief Has the effects whose glyph values changed fade out their old glyphs, where the change has a transition
        void beginEffectFades();

        /// @brief Fades out an effect's glyphs at the values its mesh was built with, unless the change takes no time
        static void beginFade(EffectFade* fade, const f32 progress, const f32 width, const Vector2& offset);

        /// @brief Draws an effect's glyphs, crossfading from the glyphs at its old values while the change runs
        static void drawFading(Shader& shader, GlyphMesh* mesh, EffectFade* fade, const f32 progress);

#if defined(RFG_RENDERER_LIBOGC)
        /// @brief How a glyph's cluster lies in a jitter's pose: moved, scaled and turned around its middle
        struct JitterPose
        {
            Vector2
                _Offset { 0.0f },
                _Scale { 1.0f };
            f32 _Angle { 0.0f };
        };

        /// @brief Draws a layer's glyphs with its fill, cut at the parent's edges
        /// @param writesDepth Has a text without other layers write its depth at once
        void drawMesh(const GxFill& fill, const GlyphMesh& mesh, const Matrix4& translation, const bool writesDepth) const;

        /// @brief Writes the depth alone, where a mesh's glyphs are
        void drawMeshDepth(const GlyphMesh& mesh, const Matrix4& translation) const;

        /// @brief Hands a mesh's glyphs to GX page by page
        void drawPages(const GxFill& fill, const GlyphMesh& mesh, const Matrix4& translation, const u32 pass) const;

        /// @brief drawFading for GX
        void drawFading(const GxFill& fill, const GlyphMesh& mesh, EffectFade* fade, const f32 progress, const Matrix4& translation) const;

        /// @brief The size a text's fill runs over, at least a pixel each way
        Vector2 getFillSize() const;

        /// @brief Whether anything but the glyphs is drawn
        bool hasEffects() const;

        /// @brief GlyphJitter.glsl in C++: the pose a cluster shows now on its way from one to the next
        JitterPose getJitterPose(const u32 cluster) const;

        /// @brief GlyphPulse.glsl in C++. The value a cluster takes, and its pose at that value
        f32 getPulseValue(const u32 cluster) const;
        JitterPose pulsePose(const JitterPose& pose, const f32 value) const;

        JitterPose getJitterPose(const u32 cluster, const u32 number, const GlyphJitter& jitter) const;
        static u32 hashJitter(u32 value);
        static f32 getJitterRandom(const u32 key, const u32 channel);
#endif

        /// @brief Whether the shadow, glow or inner glow was shown, blurred, widened or moved since their glyphs were laid out
        bool areEffectMeshesStale() const;

        /// @brief How far a glyph placed by itself (its font can't shape) moves the pen along its line: its advance, or one em in a column
        f32 getAdvance(const Glyph& glyph, const f32 scale) const;

        /// @brief The baseline origin of a placed glyph so far along a line: from its shaped offsets, or as getPen places one unshaped
        Vector2 getPlacedPen(const uSize line, const f32 along, const PlacedGlyph& placed, const Glyph* glyph, const f32 scale) const;

        /// @brief How far a placed glyph moves the pen along its line.
        f32 getPlacedAdvance(const PlacedGlyph& placed, const Glyph* glyph, const f32 scale) const;

        /// @brief The baseline origin of a glyph so far along a line; in a column the glyph is centered across it
        Vector2 getPen(const uSize line, const f32 along, const f32 horizontalAdvance) const;

        /// @brief The left edge of a line's column, from the text's left edge
        f32 getColumnLeft(const uSize line) const;
        uSize getLineCount() const;

        /// @brief The boundary on a line closest to a distance along it, or the end of the text if there is no such line
        uSize getClosestOnLine(const uSize line, const f32 along) const;

        /// @brief Whether a boundary lies inside a cluster (an emoji sequence, a ligature, a letter with its marks), where the caret never goes
        bool isInsideCluster(const uSize boundary) const;

        Projection& _projection;
        Vector2 _glyphSize { 16.0f };
        f32
            _fontSize { 16.0f },
            _rasterSize { 16.0f }; //the glyphs' size in the atlas (_fontKey). The font size, larger where perspective shows it larger
        static constexpr f32 _maxRasterScale { 4.0f }; //how much larger than the font size glyphs are drawn at most
        PlatformBridge::Fonts::Slant _fontSlant { PlatformBridge::Fonts::Slant::Roman };
        PlatformBridge::Fonts::Weight _fontWeight { PlatformBridge::Fonts::Weight::Normal };
        u32 _fontKey { 0 }; // the size's key among the font's atlasses
        const FontInfo* _fontInfo { nullptr };
        DoubleEncodedString _text;
        TextAlignment _textAlignment { TextAlignment::Left };
        TextFlow _textFlow { TextFlow::Horizontal };
        bool _isWordWrapEnabled { false };
        f32 _colorGlyphTint { 0.0f };
        MaskSpan _maskSpan { MaskSpan::WholeText };
        f32 _textPadding { 0.0f };
        f32 _letterSpacing { 0.0f }; //in pixels.
        f32 _scrollOffset { 0.0f };
        f32 _lineScrollOffset { 0.0f }; //across the lines, see SetLineScrollOffset
        f32
            _scrollSpeed { 0.0f }, //pixels per second
            _scrollDistance { 0.0f }, //how far the scroll moved the text from its aligned place
            _scrollRepeatGap { 0.0f }; //pixels between a repeating text's end and its next repeat
        static constexpr i32 _maxScrollCopyCount { 256 }; //repeats drawn at most, so a tiny text in a huge box stays cheap
        StepClock _scrollClock {}; //the time between draws, which the scroll moves on by
        bool _isSpanStale { false }, //the text, the font, the size, the flow, the wrapping or the letter spacing changed: the lines are shaped again
            _isMeshStale { false }, //the outline or an effect changed: the glyphs' quads are built again
            _isPlacementStale { false }, //the position, the parent, the alignment, the scroll offset or the rotation changed
            _isScrollRepeatEnabled { false },
            _isScrollWhenCutEnabled { false },
            _hasUnsmoothedGlyphs { false }; //some glyphs come from a bitmap font, see snapToPixels

    // geometry
        Vector3 _position { 0.0f };
        Vector2 _positionAligned { 0.0f },
            _parentSize { 0.0f },
            _textSpan { 0.0f };
        Vector3 _rotation { 0.0f };
        f32 _ascender { 0.0f }, // the font's line metrics at the glyph size
            _descender { 0.0f },
            _lineHeight { 0.0f };
        Matrix4
            _translationMatrix {},
            _rotationMatrix {};
        static inline constinit const f32 _1emFraction { 0.00390625f };
        static constexpr f32 _sameSpotDistance { 0.01f }; //boundaries closer than this along a line are at the same spot
        static inline const Vector4 _defaultColor { 1.0f }; //what a text shows before it is given colors
        std::vector<LineRange> _lineRanges {}; //per line, laid out with the shaped lines.
        std::vector<std::vector<PlacedGlyph>> _shapedLines {}; //each line's glyphs, shaped when the text, the font or the flow changes
        std::vector<bool> _isLineRightToLeft {}; //per line, whether it reads right to left, which sets it against the text's right edge
        std::vector<f32> _lineWidths {}; //per line, how far it reaches across
        std::vector<f32> _glyphPositions {}; //where each boundary sits along its line
        std::vector<uSize> _glyphLines {};
        std::vector<Vector2> _characterSpans {}; //per boundary, the stretch along the line its character's glyphs cover
        std::vector<bool> _isInsideCluster {}; //per boundary, whether it sits between the characters of one cluster
        TextAnchor _anchor { TextAnchor::Center };

    // mesh
        GlyphMesh
            _mesh {},
            _outlineMesh {},
            _shadowMesh {},
            _glowMesh {},
            _innerGlowMesh {};
        EffectFade
            _shadowFade {},
            _glowFade {},
            _innerGlowFade {};

    // outline
        TextOutline _outline {};
        f32 _outlineWidth { 0.0f };
        static constexpr f32 _outlineDepthOffset { 0.001f }; //behind the glyphs, well within the step between widgets

    // drop shadow
        DropShadow _dropShadow {};
        f32 _shadowMeshBlur { 0.0f }; //the blur the shadow mesh was built with
        bool _hasShadowMesh { false }; //whether the mesh was built with the shadow shown
        static constexpr f32 _shadowDepthOffset { 0.002f }; //behind the outline

    // glow
        Glow _glow {};
        f32 _glowMeshWidth { 0.0f }; //the width the glow mesh was built with
        bool _hasGlowMesh { false }; //whether the mesh was built with the glow shown
        static constexpr f32 _glowDepthOffset { 0.0015f }; //between the outline and the drop shadow

    // inner glow
        InnerGlow _innerGlow {};
        f32 _innerGlowMeshWidth { 0.0f }; //the width the inner glow mesh was built with
        Vector2 _innerGlowMeshOffset { 0.0f }; //and the offset
        bool _hasInnerGlowMesh { false }; //whether the mesh was built with the inner glow shown
        static constexpr f32 _innerGlowDepthOffset { 0.0005f }; //just in front of the glyphs, which it lies over

    // glyph jitter
        GlyphJitter _glyphJitter {}; //as set, which the next pose takes
        GlyphJitter
            _jitterFrom {}, //the settings of the pose glided from
            _jitterTo {}; //and of the pose shown, or glided to
        u32
            _jitterFromPose { 0 },
            _jitterPose { 0 }, //counted on from the first, so every pose draws other random values
            _jitterSeed { 0 }; //its own, so two texts with the same string jitter apart
        f32 _jitterProgress { 1.0f }; //how far the glide to the pose shown has come, eased. 1 in step mode
        std::chrono::steady_clock::time_point _jitterPoseStart {};
        static inline u32 _nextJitterSeed { 0 };
        static constexpr f32 _maxJitterScaleRange { 0.95f }; //so a glyph never shrinks to nothing or turns inside out

    // glyph pulse
        GlyphPulse _glyphPulse {};
        std::array<f32, GlyphPulse::_MaxValueCount> _pulseValues {}; //as read for this draw
        uSize _pulseValueCount { 0 }; //0 while the glyphs rest
        f32 _pulseLastCluster { 1.0f }; //the index of the last character, which takes the last value
    };
}