#pragma once
#include "SvgDrawing.hpp"
#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief Reads an SVG's shapes, outlines, fills and strokes into an SvgDrawing, so they can be drawn from their paths instead of
    ///        a picture. It reads the XML itself and every path, transform and style by hand, since the file may come from anywhere.
    ///        Reads <path>, <rect>, <circle>, <ellipse>, <line>, <polyline> and <polygon> inside <svg>, <g> and <a>. Gradients and
    ///        patterns, filters, masks, clip paths, markers, dashes, text, images, <use> and style sheets are left out with a warning
    class SvgReader
    {
    public:
        /// @brief Reads an SVG from its text.
        /// @return Nothing when the text isn't well-formed XML, nests deeper than MaximumDepth or its root isn't an <svg>
        static std::optional<SvgDrawing> Read(std::string_view source);

        /// @brief How deep elements may nest, so a crafted file can't use up the stack while it is read
        static constexpr uSize MaximumDepth { 256 };

    private:
        SvgReader() = delete;
        SvgReader(const SvgReader&) = delete;
        SvgReader(SvgReader&&) = delete;
        auto operator =(const SvgReader&) = delete;
        auto operator =(SvgReader&&) = delete;

        struct XmlAttribute
        {
            std::string
                _Name {},
                _Value {};
        };

        /// @brief An element of the XML, its children by their index among all elements
        struct XmlElement
        {
            std::string _Name {};
            std::vector<XmlAttribute> _Attributes {};
            std::vector<uSize> _Children {};
        };

        enum class PaintType : u32
        {
            None,
            Color,
            CurrentColor
        };

        struct Paint
        {
            PaintType _Type { PaintType::None };
            glm::vec4 _Color { 0.0f };
        };

        /// @brief The style properties an element hands down to its children, and the opacity of the groups around it
        struct Style
        {
            Paint
                _Fill { ._Type = PaintType::Color, ._Color = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f) },
                _Stroke { ._Type = PaintType::None, ._Color = glm::vec4(0.0f) };
            glm::vec4 _Color { 0.0f, 0.0f, 0.0f, 1.0f }; //what currentColor stands for
            f32
                _FillOpacity { 1.0f },
                _StrokeOpacity { 1.0f },
                _StrokeWidth { 1.0f },
                _MiterLimit { 4.0f },
                _Opacity { 1.0f }; //the element's own opacity times its groups'
            SvgFillRule _FillRule { SvgFillRule::NonZero };
            SvgLineJoin _Join { SvgLineJoin::Miter };
            SvgLineCap _Cap { SvgLineCap::Butt };
            bool
                _Visible { true },
                _Dashed { false },
                _HasMarkers { false };
        };

        /// @brief What is known while the elements are read: the drawing so far and the view box percentages refer to
        struct Reading
        {
            const std::vector<XmlElement>& _Elements;
            SvgDrawing& _Drawing;
            glm::vec2 _ViewBoxSize { 0.0f };
        };

    //XML
        /// @brief Reads the XML into elements, the root first. Comments, processing instructions, the DOCTYPE and text are skipped;
        ///        entities other than the five predefined ones and character references stay as they are writte
        /// @return false when it isn't well-formed, or nests deeper than MaximumDepth
        static bool readXml(std::string_view source, std::vector<XmlElement>& elements);

        /// @brief Reads a start tag's name and attributes from just after its '<'. Leaves position after its '>'
        /// @return false when the tag is broken
        static bool readStartTag(std::string_view source, uSize& position, XmlElement& element, bool& isEmpty);

        /// @brief Replaces the predefined entities and character references in an attribute's value
        static std::string decodeEntities(std::string_view text);

        /// @brief Appends a code point as UTF-8. Leaves out surrogates and values past Unicode's end
        static void appendUtf8(std::string& text, const u32 codePoint);

        /// @brief Returns the attribute's value, or nullptr when the element has none of that name
        static const std::string* findAttribute(const XmlElement& element, std::string_view name);

        /// @brief Returns the attribute's value, or the fallback when the element has none of that name
        static std::string attributeOr(const XmlElement& element, std::string_view name, std::string_view fallback);

        /// @brief Returns the element's name, or nothing for a name with a prefix. Such an element belongs to another vocabulary,
        ///        and lunasvg doesn't draw one with svg. Either, so both of SvgImage's ways show the same
        static std::string_view localName(const XmlElement& element);

    //Elements
        /// @brief Reads the root's size, view box and placement of the view box, and then its children
        static void readRoot(Reading& reading, const XmlElement& root);

        /// @brief Returns the root's view box as its left, top, width and height, or nothing when it has none or an empty one
        static std::optional<glm::vec4> readViewBox(const XmlElement& root);

        /// @brief Returns the matrix that places the view box in the drawing's size, as the root's preserveAspectRatio says
        static glm::mat3 viewBoxTransform(const XmlElement& root, const glm::vec4& viewBox, const glm::vec2& size);

        /// @brief Reads an element and, for a group, its children. The depth is bounded by readXml's MaximumDepth
        static void readElement(Reading& reading, const uSize index, const glm::mat3& transform, const Style& parentStyle);

        /// @brief Reads every child of the element at index
        static void readChildren(Reading& reading, const uSize index, const glm::mat3& transform, const Style& style);

        /// @brief Returns the outlines of a basic shape or path, in its own coordinates. Empty for any other element
        static std::vector<SvgContour> readOutlines(Reading& reading, const XmlElement& element, std::string_view name);

        /// @brief Adds a shape to the drawing with its outlines transformed, unless it is hidden, has no outlines or paints nothing
        static void addShape(Reading& reading, const XmlElement& element, std::vector<SvgContour> contours, const glm::mat3& transform, const Style& style);

        /// @brief Returns the paint's color with the opacities multiplied in, or nothing for no paint
        static std::optional<glm::vec4> resolvePaint(const Paint& paint, const Style& style, const f32 opacity);

        /// @brief Returns the matrix of the element's transform attribute, or the identity when it has none or it can't be read
        static glm::mat3 readTransform(Reading& reading, const XmlElement& element);

        /// @brief Returns the length attribute in pixels, or the fallback when it is missing or can't be read
        static f32 readLength(const XmlElement& element, std::string_view name, const f32 reference, const f32 fallback);

        /// @brief Adds a warning, unless the drawing has it already
        static void warn(SvgDrawing& drawing, std::string message);

    //Styles
        /// @brief Returns the element's style: its presentation attributes, then its style attribute, over what its parent hands down
        /// @return Nothing when it isn't displayed, so neither it nor its children are drawn
        static std::optional<Style> resolveStyle(Reading& reading, const XmlElement& element, const Style& parent);

        /// @brief Sets one style property. Unknown properties and values that can't be read leave the style as it is. The element's
        ///        own opacity and whether it is displayed aren't handed down, so they are set apart
        static void applyProperty(Reading& reading, std::string_view name, std::string_view value, Style& style, f32& ownOpacity, bool& displayed, const Style& parent);

        /// @brief Sets the property back to the parent's value, for the value inherit
        static void inheritProperty(std::string_view name, Style& style, const Style& parent);

        /// @brief Returns a paint: none, currentColor, a color, or a url's fallback color
        static std::optional<Paint> parsePaint(Reading& reading, std::string_view text);

        /// @brief Returns a CSS color as straight RGBA from 0 to 1: #rgb, #rgba, #rrggbb, #rrggbbaa, rgb(), rgba(), transparent or one
        ///        of the named colors
        static std::optional<glm::vec4> parseColor(std::string_view text);

        /// @brief Returns an opacity from 0 to 1, from a number or a percentage
        static std::optional<f32> parseOpacity(std::string_view text);

    //Geometry
        /// @brief Returns a transform list's matrix: matrix, translate, scale, rotate, skewX and skewY, applied right to left
        static std::optional<glm::mat3> parseTransform(std::string_view text);

        /// @brief Returns a path's outlines from its d attribute. A path that stops making sense is read up to there, with a warning
        static std::vector<SvgContour> parsePathData(Reading& reading, std::string_view data);

        /// @brief Appends an elliptical arc to the contour as up to four cubic curves, as the SVG specification's appendix converts it
        static void appendArc(SvgContour& contour, const glm::vec2& from, glm::vec2 radii, const f32 degrees, const bool largeArc, const bool sweep, const glm::vec2& to);

        static void appendLine(SvgContour& contour, const glm::vec2& end);
        static void appendCubic(SvgContour& contour, const glm::vec2& control1, const glm::vec2& control2, const glm::vec2& end);

        /// @brief Returns a rectangle's outline, its corners rounded by the radii
        static SvgContour rectangleContour(const glm::vec2& position, const glm::vec2& size, const glm::vec2& radii);

        /// @brief Returns an ellipse's outline as four cubic curves
        static SvgContour ellipseContour(const glm::vec2& center, const glm::vec2& radii);

        /// @brief Returns the outline through a points attribute's coordinate pairs
        static std::vector<SvgContour> pointsContours(std::string_view points, const bool closed);

        /// @brief Returns the point moved by the transform
        static glm::vec2 transformPoint(const glm::mat3& transform, const glm::vec2& point);

        static glm::mat3 translation(const glm::vec2& offset);
        static glm::mat3 scaling(const glm::vec2& factors);

        /// @brief How far along its tangents a cubic curve's control points lie to follow a quarter of a circle, of the radius
        static constexpr f32 _arcControl { 0.5522847498f };

    //Text
        /// @brief Reads a number at the position and moves past it
        static std::optional<f32> readNumber(std::string_view text, uSize& position);

        /// @brief Reads an arc's flag, 0 or 1, which may stand right before the next number
        static std::optional<bool> readFlag(std::string_view text, uSize& position);

        /// @brief Moves past spaces and at most one comma
        static void skipSeparator(std::string_view text, uSize& position);

        static void skipSpaces(std::string_view text, uSize& position);
        static bool isSpace(const char character);
        static std::string_view trim(std::string_view text);
        static std::string toLower(std::string_view text);

        /// @brief Returns a length in pixels. A number with px, pt, pc, mm, cm, in, em, ex, % of the reference or no unit
        static std::optional<f32> parseLength(std::string_view text, const f32 reference);

        /// @brief The CSS named colors, by lowercase name, as 0xRRGGBB
        struct NamedColor
        {
            std::string_view _Name;
            u32 _Rgb;
        };

        static const std::array<NamedColor, 148> _namedColors;
    };
}
