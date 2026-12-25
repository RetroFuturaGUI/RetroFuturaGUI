#include "SvgReader.hpp"
#include "Math.hpp"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <utility>

std::optional<RetroFuturaGUI::SvgDrawing> RetroFuturaGUI::SvgReader::Read(std::string_view source)
{
    std::vector<XmlElement> elements {};

    if(!readXml(source, elements))
        return std::nullopt;

    if("svg" != localName(elements.front()))
        return std::nullopt;

    SvgDrawing drawing {};
    Reading reading { ._Elements = elements, ._Drawing = drawing, ._ViewBoxSize = Vector2(0.0f) };
    readRoot(reading, elements.front());
    return drawing;
}

bool RetroFuturaGUI::SvgReader::readXml(std::string_view source, std::vector<XmlElement>& elements)
{
    std::vector<uSize> open {}; //the elements whose end tag is still to come, innermost last
    uSize position { 0 };

    while(source.size() > position)
    {
        const uSize tagStart { source.find('<', position) };

        if(std::string_view::npos == tagStart)
            break;

        const std::string_view tag { source.substr(tagStart) };

        if(tag.starts_with("<!--") || tag.starts_with("<![CDATA[") || tag.starts_with("<?"))
        {
            const std::string_view closing { tag.starts_with("<!--") ? "-->" : (tag.starts_with("<?") ? "?>" : "]]>") };
            const uSize end { source.find(closing, tagStart + 2) };

            if(std::string_view::npos == end)
                return false;

            position = end + closing.size();
            continue;
        }

        if(tag.starts_with("<!"))
        {
            //A DOCTYPE, its internal subset in brackets. The entities it declares are never expanded
            uSize bracketDepth { 0 };
            char quote { 0 };
            position = tagStart + 2;

            for(; source.size() > position; ++position)
            {
                const char character { source[position] };

                if(0 != quote)
                {
                    quote = quote == character ? 0 : quote;
                    continue;
                }

                if('"' == character || '\'' == character)
                    quote = character;
                else if('[' == character)
                    ++bracketDepth;
                else if(']' == character && 0 < bracketDepth)
                    --bracketDepth;
                else if('>' == character && 0 == bracketDepth)
                    break;
            }

            if(source.size() <= position)
                return false;

            ++position;
            continue;
        }

        if(tag.starts_with("</"))
        {
            const uSize end { source.find('>', tagStart + 2) };

            if(std::string_view::npos == end)
                return false;

            const std::string_view name { trim(source.substr(tagStart + 2, end - tagStart - 2)) };

            if(open.empty() || name != elements[open.back()]._Name)
                return false;

            open.pop_back();
            position = end + 1;
            continue;
        }

        //A second root, or an element nested deeper than the stack may go, isn't read
        if(open.empty() && !elements.empty())
            return false;

        if(MaximumDepth <= open.size())
            return false;

        XmlElement element {};
        bool isEmpty { false };
        position = tagStart + 1;

        if(!readStartTag(source, position, element, isEmpty))
            return false;

        const uSize index { elements.size() };

        if(!open.empty())
            elements[open.back()]._Children.push_back(index);

        elements.push_back(std::move(element));

        if(!isEmpty)
            open.push_back(index);
    }

    return open.empty() && !elements.empty();
}

bool RetroFuturaGUI::SvgReader::readStartTag(std::string_view source, uSize& position, XmlElement& element, bool& isEmpty)
{
    const auto isNameEnd = [](const char character) { return isSpace(character) || '/' == character || '>' == character || '=' == character; };
    const auto readName = [&source, &position, &isNameEnd]()
    {
        const uSize start { position };

        while(source.size() > position && !isNameEnd(source[position]))
            ++position;

        return source.substr(start, position - start);
    };

    element._Name = std::string(readName());

    if(element._Name.empty())
        return false;

    while(true)
    {
        skipSpaces(source, position);

        if(source.size() <= position)
            return false;

        if('>' == source[position])
        {
            ++position;
            isEmpty = false;
            return true;
        }

        if('/' == source[position])
        {
            if(source.size() <= position + 1 || '>' != source[position + 1])
                return false;

            position += 2;
            isEmpty = true;
            return true;
        }

        const std::string_view name { readName() };
        skipSpaces(source, position);

        if(name.empty() || source.size() <= position || '=' != source[position])
            return false;

        ++position;
        skipSpaces(source, position);

        if(source.size() <= position || ('"' != source[position] && '\'' != source[position]))
            return false;

        const uSize valueEnd { source.find(source[position], position + 1) };

        if(std::string_view::npos == valueEnd)
            return false;

        element._Attributes.push_back(XmlAttribute { ._Name = std::string(name), ._Value = decodeEntities(source.substr(position + 1, valueEnd - position - 1)) });
        position = valueEnd + 1;
    }
}

std::string RetroFuturaGUI::SvgReader::decodeEntities(std::string_view text)
{
    static constexpr std::array<std::pair<std::string_view, char>, 5> predefined
    {
        std::pair { "lt", '<' }, std::pair { "gt", '>' }, std::pair { "amp", '&' }, std::pair { "quot", '"' }, std::pair { "apos", '\'' }
    };

    std::string decoded {};
    decoded.reserve(text.size());
    uSize position { 0 };

    while(text.size() > position)
    {
        //The longest one read is a character reference like &#x10FFFF;, so the ; is looked for only that far, which keeps a
        //long value without one from being searched again for every character.
        const uSize end { '&' == text[position] ? text.substr(position, 12).find(';') : std::string_view::npos };

        if(std::string_view::npos == end)
        {
            decoded.push_back(text[position]);
            ++position;
            continue;
        }

        const std::string_view entity { text.substr(position + 1, end - 1) };
        const auto named { std::ranges::find(predefined, entity, &std::pair<std::string_view, char>::first) };

        if(predefined.end() != named)
        {
            decoded.push_back(named->second);
            position += end + 1;
            continue;
        }

        const bool isHex { 2 <= entity.size() && '#' == entity[0] && ('x' == entity[1] || 'X' == entity[1]) };
        const std::string_view digits { entity.substr(std::min<uSize>(entity.size(), isHex ? 2 : 1)) };
        u32 codePoint { 0 };
        const std::from_chars_result result { std::from_chars(digits.data(), digits.data() + digits.size(), codePoint, isHex ? 16 : 10) };

        if(!entity.starts_with('#') || digits.empty() || std::errc() != result.ec || digits.data() + digits.size() != result.ptr)
        {
            decoded.push_back(text[position]);
            ++position;
            continue;
        }

        appendUtf8(decoded, codePoint);
        position += end + 1;
    }

    return decoded;
}

void RetroFuturaGUI::SvgReader::appendUtf8(std::string& text, const u32 codePoint)
{
    if(0x10FFFF < codePoint || (0xD800 <= codePoint && 0xDFFF >= codePoint))
        return;

    if(0x80 > codePoint)
    {
        text.push_back(static_cast<char>(codePoint));
        return;
    }

    if(0x800 > codePoint)
    {
        text.push_back(static_cast<char>(0xC0 | (codePoint >> 6)));
        text.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        return;
    }

    if(0x10000 > codePoint)
    {
        text.push_back(static_cast<char>(0xE0 | (codePoint >> 12)));
        text.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
        text.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        return;
    }

    text.push_back(static_cast<char>(0xF0 | (codePoint >> 18)));
    text.push_back(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
    text.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
    text.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
}

const std::string* RetroFuturaGUI::SvgReader::findAttribute(const XmlElement& element, std::string_view name)
{
    for(const XmlAttribute& attribute : element._Attributes)
    {
        if(name == attribute._Name)
            return &attribute._Value;
    }

    return nullptr;
}

std::string RetroFuturaGUI::SvgReader::attributeOr(const XmlElement& element, std::string_view name, std::string_view fallback)
{
    const std::string* value { findAttribute(element, name) };

    if(!value)
        return std::string(fallback);

    return *value;
}

std::string_view RetroFuturaGUI::SvgReader::localName(const XmlElement& element)
{
    const std::string_view name { element._Name };

    if(std::string_view::npos != name.find(':'))
        return {};

    return name;
}

void RetroFuturaGUI::SvgReader::readRoot(Reading& reading, const XmlElement& root)
{
    const std::optional<Vector4> viewBox { readViewBox(root) };
    const Vector2 viewBoxSize { viewBox.value_or(Vector4(0.0f))._Z, viewBox.value_or(Vector4(0.0f))._W };
    Vector2 size { readLength(root, "width", viewBoxSize._X, 0.0f), readLength(root, "height", viewBoxSize._Y, 0.0f) };

    //A missing side follows the view box's proportions, or the other side's; without either, CSS's default of 300 by 150.
    if(0.0f >= size._X && 0.0f >= size._Y)
        size = viewBox ? viewBoxSize : Vector2(300.0f, 150.0f);
    else if(0.0f >= size._X)
        size._X = viewBox ? size._Y * viewBoxSize._X / viewBoxSize._Y : 300.0f;
    else if(0.0f >= size._Y)
        size._Y = viewBox ? size._X * viewBoxSize._Y / viewBoxSize._X : 150.0f;

    reading._Drawing._Size = size;
    reading._ViewBoxSize = viewBox ? viewBoxSize : size;

    const std::optional<Style> style { resolveStyle(reading, root, Style {}) };

    if(!style)
        return;

    const Matrix3 placement { viewBox ? viewBoxTransform(root, *viewBox, size) : Matrix3() };
    readChildren(reading, 0, readTransform(reading, root) * placement, *style);
}

std::optional<RetroFuturaGUI::Vector4> RetroFuturaGUI::SvgReader::readViewBox(const XmlElement& root)
{
    const std::string* text { findAttribute(root, "viewBox") };

    if(!text)
        return std::nullopt;

    std::array<f32, 4> values {};
    uSize position { 0 };
    skipSpaces(*text, position);

    for(f32& value : values)
    {
        const std::optional<f32> number { readNumber(*text, position) };

        if(!number)
            return std::nullopt;

        value = *number;
        skipSeparator(*text, position);
    }

    if(0.0f >= values[2] || 0.0f >= values[3])
        return std::nullopt;

    return Vector4(values[0], values[1], values[2], values[3]);
}

RetroFuturaGUI::Matrix3 RetroFuturaGUI::SvgReader::viewBoxTransform(const XmlElement& root, const Vector4& viewBox, const Vector2& size)
{
    const std::string placement { toLower(trim(attributeOr(root, "preserveAspectRatio", "xMidYMid meet"))) };
    const Vector2
        boxSize { viewBox._Z, viewBox._W },
        factors { size / boxSize };

    if(placement.starts_with("none"))
        return scaling(factors) * translation(-viewBox.GetXY());

    //Meet shows the whole view box, slice covers the size with it; the align words say where the rest goes.
    const f32 factor { std::string::npos != placement.find("slice") ? std::max(factors._X, factors._Y) : std::min(factors._X, factors._Y) };
    const Vector2 align
    {
        std::string::npos != placement.find("xmin") ? 0.0f : (std::string::npos != placement.find("xmax") ? 1.0f : 0.5f),
        std::string::npos != placement.find("ymin") ? 0.0f : (std::string::npos != placement.find("ymax") ? 1.0f : 0.5f)
    };

    return translation((size - boxSize * factor) * align) * scaling(Vector2(factor)) * translation(-viewBox.GetXY());
}

void RetroFuturaGUI::SvgReader::readElement(Reading& reading, const uSize index, const Matrix3& transform, const Style& parentStyle)
{
    //Drawn only where something refers to them, which isn't read.
    static constexpr std::array<std::string_view, 13> definitions
    {
        "defs", "symbol", "clipPath", "mask", "pattern", "linearGradient", "radialGradient", "marker", "filter", "metadata", "title", "desc", "script"
    };
    static constexpr std::array<std::pair<std::string_view, std::string_view>, 9> leftOut
    {
        std::pair { "text", "text is left out" },
        std::pair { "image", "embedded images are left out" },
        std::pair { "use", "<use> elements are left out" },
        std::pair { "foreignObject", "foreign objects are left out" },
        std::pair { "style", "style sheets (<style>) are left out" },
        std::pair { "animate", "animations are left out" },
        std::pair { "animateMotion", "animations are left out" },
        std::pair { "animateTransform", "animations are left out" },
        std::pair { "set", "animations are left out" }
    };

    const XmlElement& element { reading._Elements[index] };
    const std::string_view name { localName(element) };

    if(name.empty() || definitions.end() != std::ranges::find(definitions, name))
        return;

    const auto unsupported { std::ranges::find(leftOut, name, &std::pair<std::string_view, std::string_view>::first) };

    if(leftOut.end() != unsupported)
    {
        warn(reading._Drawing, std::string(unsupported->second));
        return;
    }

    const std::optional<Style> style { resolveStyle(reading, element, parentStyle) };

    if(!style)
        return;

    const Matrix3 elementTransform { transform * readTransform(reading, element) };
    const bool isGroup { "g" == name || "a" == name || "switch" == name || "svg" == name };
    const bool paintsTwice { PaintType::None != style->_Fill._Type && PaintType::None != style->_Stroke._Type };

    //Exact only for a single fill or stroke; a group would have to be drawn on its own first and then faded as a whole.
    if(parentStyle._Opacity > style->_Opacity && (isGroup || paintsTwice))
        warn(reading._Drawing, "opacity is applied to each fill and stroke on its own, so where they overlap they show through each other");

    if("g" == name || "a" == name || "switch" == name)
    {
        readChildren(reading, index, elementTransform, *style);
        return;
    }

    if("svg" == name)
    {
        warn(reading._Drawing, "nested <svg> elements are drawn as groups, without a view box of their own");
        const Vector2 offset { readLength(element, "x", reading._ViewBoxSize._X, 0.0f), readLength(element, "y", reading._ViewBoxSize._Y, 0.0f) };
        readChildren(reading, index, elementTransform * translation(offset), *style);
        return;
    }

    addShape(reading, element, readOutlines(reading, element, name), elementTransform, *style);
}

void RetroFuturaGUI::SvgReader::readChildren(Reading& reading, const uSize index, const Matrix3& transform, const Style& style)
{
    for(const uSize child : reading._Elements[index]._Children)
        readElement(reading, child, transform, style);
}

std::vector<RetroFuturaGUI::SvgContour> RetroFuturaGUI::SvgReader::readOutlines(Reading& reading, const XmlElement& element, std::string_view name)
{
    const Vector2 view { reading._ViewBoxSize };
    const f32 diagonal { std::sqrt(0.5f * (view._X * view._X + view._Y * view._Y)) }; //what percentages of a radius refer to.

    if("path" == name)
        return parsePathData(reading, attributeOr(element, "d", ""));

    if("rect" == name)
    {
        const Vector2
            position { readLength(element, "x", view._X, 0.0f), readLength(element, "y", view._Y, 0.0f) },
            size { readLength(element, "width", view._X, 0.0f), readLength(element, "height", view._Y, 0.0f) };

        if(0.0f >= size._X || 0.0f >= size._Y)
            return {};

        //A missing radius takes the other's value, and neither may pass half the side.
        Vector2 radii { readLength(element, "rx", view._X, -1.0f), readLength(element, "ry", view._Y, -1.0f) };
        radii._X = 0.0f > radii._X ? radii._Y : radii._X;
        radii._Y = 0.0f > radii._Y ? radii._X : radii._Y;
        radii = Vector2::Clamp(radii, Vector2(0.0f), size * 0.5f);
        return { rectangleContour(position, size, radii) };
    }

    if("circle" == name || "ellipse" == name)
    {
        const Vector2 center { readLength(element, "cx", view._X, 0.0f), readLength(element, "cy", view._Y, 0.0f) };
        //An ellipse needs both radii, as lunasvg draws it, so both of SvgImage's ways show the same.
        const Vector2 radii
        {
            "ellipse" == name ? Vector2(readLength(element, "rx", view._X, 0.0f), readLength(element, "ry", view._Y, 0.0f)) : Vector2(readLength(element, "r", diagonal, 0.0f))
        };

        if(0.0f >= radii._X || 0.0f >= radii._Y)
            return {};

        return { ellipseContour(center, radii) };
    }

    if("line" == name)
    {
        SvgContour contour { ._Start = Vector2(readLength(element, "x1", view._X, 0.0f), readLength(element, "y1", view._Y, 0.0f)), ._Segments = {}, ._Closed = false };
        appendLine(contour, Vector2(readLength(element, "x2", view._X, 0.0f), readLength(element, "y2", view._Y, 0.0f)));
        return { contour };
    }

    if("polyline" == name || "polygon" == name)
        return pointsContours(attributeOr(element, "points", ""), "polygon" == name);

    return {};
}

void RetroFuturaGUI::SvgReader::addShape(Reading& reading, const XmlElement& element, std::vector<SvgContour> contours, const Matrix3& transform, const Style& style)
{
    if(!style._Visible)
        return;

    std::erase_if(contours, [](const SvgContour& contour) { return contour._Segments.empty(); });

    if(contours.empty())
        return;

    //A stroke grows with the transform's area, which is exact for uniform scaling.
    const f32 width { style._StrokeWidth * std::sqrt(std::abs(transform.GetDeterminant())) };
    const std::optional<Vector4>
        fill { resolvePaint(style._Fill, style, style._FillOpacity) },
        strokeColor { resolvePaint(style._Stroke, style, style._StrokeOpacity) };
    std::optional<SvgStroke> stroke {};

    if(strokeColor && 0.0f < width)
        stroke = SvgStroke { ._Color = *strokeColor, ._Width = width, ._MiterLimit = style._MiterLimit, ._Join = style._Join, ._Cap = style._Cap };

    if(stroke && style._Dashed)
        warn(reading._Drawing, "dashed strokes are drawn solid");

    if(style._HasMarkers)
        warn(reading._Drawing, "markers are left out");

    if(!fill && !stroke)
        return;

    for(SvgContour& contour : contours)
    {
        contour._Start = transformPoint(transform, contour._Start);

        for(SvgSegment& segment : contour._Segments)
        {
            segment._Control1 = transformPoint(transform, segment._Control1);
            segment._Control2 = transformPoint(transform, segment._Control2);
            segment._End = transformPoint(transform, segment._End);
        }
    }

    reading._Drawing._Shapes.push_back(SvgShape { ._Name = attributeOr(element, "id", ""), ._Contours = std::move(contours), ._Fill = fill, ._FillRule = style._FillRule, ._Stroke = stroke });
}

std::optional<RetroFuturaGUI::Vector4> RetroFuturaGUI::SvgReader::resolvePaint(const Paint& paint, const Style& style, const f32 opacity)
{
    if(PaintType::None == paint._Type)
        return std::nullopt;

    Vector4 color { PaintType::CurrentColor == paint._Type ? style._Color : paint._Color };
    color._A *= opacity * style._Opacity;
    return color;
}

RetroFuturaGUI::Matrix3 RetroFuturaGUI::SvgReader::readTransform(Reading& reading, const XmlElement& element)
{
    const std::string* text { findAttribute(element, "transform") };

    if(!text)
        return Matrix3();

    const std::optional<Matrix3> transform { parseTransform(*text) };

    if(!transform)
    {
        warn(reading._Drawing, "transforms that can't be read are left out");
        return Matrix3();
    }

    return *transform;
}

f32 RetroFuturaGUI::SvgReader::readLength(const XmlElement& element, std::string_view name, const f32 reference, const f32 fallback)
{
    const std::string* text { findAttribute(element, name) };

    if(!text)
        return fallback;

    return parseLength(*text, reference).value_or(fallback);
}

void RetroFuturaGUI::SvgReader::warn(SvgDrawing& drawing, std::string message)
{
    if(drawing._Warnings.end() != std::ranges::find(drawing._Warnings, message))
        return;

    drawing._Warnings.push_back(std::move(message));
}

std::optional<RetroFuturaGUI::SvgReader::Style> RetroFuturaGUI::SvgReader::resolveStyle(Reading& reading, const XmlElement& element, const Style& parent)
{
    Style style { parent };
    f32 ownOpacity { 1.0f };
    bool displayed { true };

    for(const XmlAttribute& attribute : element._Attributes)
    {
        if("style" != attribute._Name)
            applyProperty(reading, attribute._Name, attribute._Value, style, ownOpacity, displayed, parent);
    }

    //The style attribute's declarations win over the presentation attributes.
    const std::string declarations { attributeOr(element, "style", "") };
    uSize position { 0 };

    while(declarations.size() > position)
    {
        const uSize end { std::min(declarations.find(';', position), declarations.size()) };
        const std::string_view declaration { std::string_view(declarations).substr(position, end - position) };
        const uSize colon { declaration.find(':') };
        position = end + 1;

        if(std::string_view::npos == colon)
            continue;

        std::string_view value { trim(declaration.substr(colon + 1)) };

        if(value.ends_with("!important"))
            value = trim(value.substr(0, value.size() - 10));

        applyProperty(reading, toLower(trim(declaration.substr(0, colon))), value, style, ownOpacity, displayed, parent);
    }

    if(!displayed)
        return std::nullopt;

    style._Opacity = parent._Opacity * ownOpacity;
    return style;
}

void RetroFuturaGUI::SvgReader::applyProperty(Reading& reading, std::string_view name, std::string_view value, Style& style, f32& ownOpacity, bool& displayed, const Style& parent)
{
    const std::string keyword { toLower(trim(value)) };
    const f32 diagonal { std::sqrt(0.5f * (reading._ViewBoxSize._X * reading._ViewBoxSize._X + reading._ViewBoxSize._Y * reading._ViewBoxSize._Y)) };

    if("inherit" == keyword)
    {
        inheritProperty(name, style, parent);
        return;
    }

    if("fill" == name)
        style._Fill = parsePaint(reading, value).value_or(style._Fill);
    else if("stroke" == name)
        style._Stroke = parsePaint(reading, value).value_or(style._Stroke);
    else if("color" == name)
        style._Color = parseColor(value).value_or(style._Color);
    else if("fill-opacity" == name)
        style._FillOpacity = parseOpacity(value).value_or(style._FillOpacity);
    else if("stroke-opacity" == name)
        style._StrokeOpacity = parseOpacity(value).value_or(style._StrokeOpacity);
    else if("opacity" == name)
        ownOpacity = parseOpacity(value).value_or(ownOpacity);
    else if("stroke-width" == name)
        style._StrokeWidth = std::max(0.0f, parseLength(value, diagonal).value_or(style._StrokeWidth));
    else if("stroke-miterlimit" == name)
        style._MiterLimit = std::max(1.0f, parseLength(value, 0.0f).value_or(style._MiterLimit));
    else if("fill-rule" == name)
        style._FillRule = "evenodd" == keyword ? SvgFillRule::EvenOdd : ("nonzero" == keyword ? SvgFillRule::NonZero : style._FillRule);
    else if("stroke-linejoin" == name)
        style._Join = "round" == keyword ? SvgLineJoin::Round : ("bevel" == keyword ? SvgLineJoin::Bevel : ("miter" == keyword || "miter-clip" == keyword || "arcs" == keyword ? SvgLineJoin::Miter : style._Join));
    else if("stroke-linecap" == name)
        style._Cap = "round" == keyword ? SvgLineCap::Round : ("square" == keyword ? SvgLineCap::Square : ("butt" == keyword ? SvgLineCap::Butt : style._Cap));
    else if("stroke-dasharray" == name)
        style._Dashed = "none" != keyword;
    else if("marker" == name || "marker-start" == name || "marker-mid" == name || "marker-end" == name)
        style._HasMarkers = "none" != keyword;
    else if("visibility" == name)
        style._Visible = "visible" == keyword ? true : ("hidden" == keyword || "collapse" == keyword ? false : style._Visible);
    else if("display" == name)
        displayed = "none" != keyword;
    else if("filter" == name && "none" != keyword)
        warn(reading._Drawing, "filters are left out");
    else if("mask" == name && "none" != keyword)
        warn(reading._Drawing, "masks are left out");
    else if("clip-path" == name && "none" != keyword)
        warn(reading._Drawing, "clip paths are left out");
}

void RetroFuturaGUI::SvgReader::inheritProperty(std::string_view name, Style& style, const Style& parent)
{
    if("fill" == name)
        style._Fill = parent._Fill;
    else if("stroke" == name)
        style._Stroke = parent._Stroke;
    else if("color" == name)
        style._Color = parent._Color;
    else if("fill-opacity" == name)
        style._FillOpacity = parent._FillOpacity;
    else if("stroke-opacity" == name)
        style._StrokeOpacity = parent._StrokeOpacity;
    else if("stroke-width" == name)
        style._StrokeWidth = parent._StrokeWidth;
    else if("stroke-miterlimit" == name)
        style._MiterLimit = parent._MiterLimit;
    else if("fill-rule" == name)
        style._FillRule = parent._FillRule;
    else if("stroke-linejoin" == name)
        style._Join = parent._Join;
    else if("stroke-linecap" == name)
        style._Cap = parent._Cap;
    else if("stroke-dasharray" == name)
        style._Dashed = parent._Dashed;
    else if("visibility" == name)
        style._Visible = parent._Visible;
}

std::optional<RetroFuturaGUI::SvgReader::Paint> RetroFuturaGUI::SvgReader::parsePaint(Reading& reading, std::string_view text)
{
    std::string keyword { toLower(trim(text)) };

    //A url can't be drawn; its fallback color can, if it names one.
    if(keyword.starts_with("url("))
    {
        warn(reading._Drawing, "gradients and patterns are left out");
        const uSize close { keyword.find(')') };
        keyword = std::string::npos == close ? std::string {} : std::string(trim(std::string_view(keyword).substr(close + 1)));

        if(keyword.empty() || keyword.starts_with("url("))
            return Paint { ._Type = PaintType::None, ._Color = Vector4(0.0f) };
    }

    if("none" == keyword)
        return Paint { ._Type = PaintType::None, ._Color = Vector4(0.0f) };

    if("currentcolor" == keyword)
        return Paint { ._Type = PaintType::CurrentColor, ._Color = Vector4(0.0f) };

    const std::optional<Vector4> color { parseColor(keyword) };

    if(!color)
        return std::nullopt;

    return Paint { ._Type = PaintType::Color, ._Color = *color };
}

std::optional<RetroFuturaGUI::Vector4> RetroFuturaGUI::SvgReader::parseColor(std::string_view text)
{
    const std::string color { toLower(trim(text)) };

    if(color.starts_with('#'))
    {
        const std::string_view digits { std::string_view(color).substr(1) };
        const auto isHexDigit = [](const char character) { return std::isxdigit(static_cast<unsigned char>(character)); };

        if(!std::ranges::all_of(digits, isHexDigit) || (3 != digits.size() && 4 != digits.size() && 6 != digits.size() && 8 != digits.size()))
            return std::nullopt;

        //Short forms repeat each digit: #fa0 is #ffaa00.
        const bool isShort { 5 > digits.size() };
        const auto channel = [&digits, isShort](const uSize index)
        {
            const auto value = [](const char character) { return static_cast<u32>(std::isdigit(static_cast<unsigned char>(character)) ? character - '0' : character - 'a' + 10); };
            return isShort ? static_cast<f32>(value(digits[index]) * 17) / 255.0f : static_cast<f32>(value(digits[index * 2]) * 16 + value(digits[index * 2 + 1])) / 255.0f;
        };
        const bool hasAlpha { 4 == digits.size() || 8 == digits.size() };
        return Vector4(channel(0), channel(1), channel(2), hasAlpha ? channel(3) : 1.0f);
    }

    if(color.starts_with("rgb(") || color.starts_with("rgba("))
    {
        std::array<f32, 4> channels { 0.0f, 0.0f, 0.0f, 1.0f };
        uSize channelCount { 0 };
        uSize position { color.find('(') + 1 };

        while(4 > channelCount)
        {
            skipSpaces(color, position);
            const std::optional<f32> number { readNumber(color, position) };

            if(!number)
                break;

            const bool isPercent { color.size() > position && '%' == color[position] };
            position += isPercent ? 1 : 0;

            //Red, green and blue go to 255 or 100%, alpha to 1 or 100%.
            const f32 full { isPercent ? 100.0f : (3 > channelCount ? 255.0f : 1.0f) };
            channels[channelCount] = std::clamp(*number / full, 0.0f, 1.0f);
            ++channelCount;

            skipSpaces(color, position);

            if(color.size() > position && (',' == color[position] || '/' == color[position]))
                ++position;
        }

        skipSpaces(color, position);

        if(3 > channelCount || color.size() <= position || ')' != color[position])
            return std::nullopt;

        return Vector4(channels[0], channels[1], channels[2], channels[3]);
    }

    if("transparent" == color)
        return Vector4(0.0f);

    const auto named { std::ranges::find(_namedColors, std::string_view(color), &NamedColor::_Name) };

    if(_namedColors.end() == named)
        return std::nullopt;

    return Vector4(static_cast<f32>((named->_Rgb >> 16) & 0xFF) / 255.0f, static_cast<f32>((named->_Rgb >> 8) & 0xFF) / 255.0f, static_cast<f32>(named->_Rgb & 0xFF) / 255.0f, 1.0f);
}

std::optional<f32> RetroFuturaGUI::SvgReader::parseOpacity(std::string_view text)
{
    const std::string_view trimmed { trim(text) };
    uSize position { 0 };
    const std::optional<f32> number { readNumber(trimmed, position) };

    if(!number)
        return std::nullopt;

    const bool isPercent { trimmed.size() > position && '%' == trimmed[position] };
    return std::clamp(isPercent ? *number / 100.0f : *number, 0.0f, 1.0f);
}

std::optional<RetroFuturaGUI::Matrix3> RetroFuturaGUI::SvgReader::parseTransform(std::string_view text)
{
    Matrix3 matrix {};
    uSize position { 0 };
    skipSpaces(text, position);

    while(text.size() > position)
    {
        const uSize nameStart { position };

        while(text.size() > position && std::isalpha(static_cast<unsigned char>(text[position])))
            ++position;

        const std::string_view name { text.substr(nameStart, position - nameStart) };
        skipSpaces(text, position);

        if(name.empty() || text.size() <= position || '(' != text[position])
            return std::nullopt;

        ++position;
        std::array<f32, 6> values {};
        uSize valueCount { 0 };

        while(true)
        {
            skipSpaces(text, position);

            if(text.size() <= position)
                return std::nullopt;

            if(')' == text[position])
                break;

            const std::optional<f32> number { readNumber(text, position) };

            if(!number || values.size() <= valueCount)
                return std::nullopt;

            values[valueCount] = *number;
            ++valueCount;
            skipSeparator(text, position);
        }

        ++position;
        const f32 radians { Math::DegreesToRadians(values[0]) };
        Matrix3 step {};

        if("matrix" == name && 6 == valueCount)
            step = Matrix3(Vector3(values[0], values[1], 0.0f), Vector3(values[2], values[3], 0.0f), Vector3(values[4], values[5], 1.0f));
        else if("translate" == name && (1 == valueCount || 2 == valueCount))
            step = translation(Vector2(values[0], values[1]));
        else if("scale" == name && (1 == valueCount || 2 == valueCount))
            step = scaling(Vector2(values[0], 1 == valueCount ? values[0] : values[1]));
        else if("rotate" == name && (1 == valueCount || 3 == valueCount))
            step = translation(Vector2(values[1], values[2])) * Matrix3(Vector3(std::cos(radians), std::sin(radians), 0.0f), Vector3(-std::sin(radians), std::cos(radians), 0.0f), Vector3(0.0f, 0.0f, 1.0f)) * translation(-Vector2(values[1], values[2]));
        else if("skewX" == name && 1 == valueCount)
            step = Matrix3(Vector3(1.0f, 0.0f, 0.0f), Vector3(std::tan(radians), 1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f));
        else if("skewY" == name && 1 == valueCount)
            step = Matrix3(Vector3(1.0f, std::tan(radians), 0.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f));
        else
            return std::nullopt;

        matrix = matrix * step;
        skipSeparator(text, position);
    }

    return matrix;
}

std::vector<RetroFuturaGUI::SvgContour> RetroFuturaGUI::SvgReader::parsePathData(Reading& reading, std::string_view data)
{
    std::vector<SvgContour> contours {};
    Vector2
        current { 0.0f },
        subpathStart { 0.0f },
        cubicControl { 0.0f }, //the last cubic's second control point, which S mirrors.
        quadraticControl { 0.0f }; //the last quadratic's control point, which T mirrors.
    char
        command { 0 },
        previous { 0 };
    uSize position { 0 };
    bool complete { true };

    const auto readValue = [&data, &position]()
    {
        const std::optional<f32> number { readNumber(data, position) };
        skipSeparator(data, position);
        return number;
    };
    const auto readPoint = [&readValue](const Vector2& origin) -> std::optional<Vector2>
    {
        const std::optional<f32> x { readValue() };

        if(!x)
            return std::nullopt;

        const std::optional<f32> y { readValue() };

        if(!y)
            return std::nullopt;

        return origin + Vector2(*x, *y);
    };

    skipSpaces(data, position);

    while(data.size() > position)
    {
        if(std::isalpha(static_cast<unsigned char>(data[position])))
        {
            command = data[position];
            ++position;
            skipSpaces(data, position);
        }
        else if(0 == command || 'z' == command || 'Z' == command)
        {
            complete = false;
            break;
        }

        const bool relative { 0 != std::islower(static_cast<unsigned char>(command)) };
        const Vector2 origin { relative ? current : Vector2(0.0f) };
        const char type { static_cast<char>(std::toupper(static_cast<unsigned char>(command))) };

        //Drawing needs a subpath; after Z, a new one starts where the closed one did.
        if('M' != type && 'Z' != type)
        {
            if(contours.empty())
            {
                complete = false;
                break;
            }

            if(contours.back()._Closed)
                contours.push_back(SvgContour { ._Start = current, ._Segments = {}, ._Closed = false });
        }

        bool read { true };

        if('M' == type)
        {
            const std::optional<Vector2> point { readPoint(origin) };
            read = point.has_value();
            current = point.value_or(current);
            subpathStart = current;

            if(read)
                contours.push_back(SvgContour { ._Start = current, ._Segments = {}, ._Closed = false });

            command = relative ? 'l' : 'L'; //more pairs after a move are lines.
        }
        else if('Z' == type)
        {
            if(!contours.empty())
                contours.back()._Closed = true;

            current = subpathStart;
        }
        else if('L' == type || 'H' == type || 'V' == type)
        {
            std::optional<Vector2> end {};

            if('L' == type)
                end = readPoint(origin);
            else if(const std::optional<f32> value { readValue() }; value)
                end = 'H' == type ? Vector2(origin._X + *value, current._Y) : Vector2(current._X, origin._Y + *value);

            read = end.has_value();

            if(read)
            {
                appendLine(contours.back(), *end);
                current = *end;
            }
        }
        else if('C' == type || 'S' == type)
        {
            const bool follows { 'C' == previous || 'S' == previous };
            const std::optional<Vector2> control1 { 'C' == type ? readPoint(origin) : std::optional<Vector2>(follows ? 2.0f * current - cubicControl : current) };
            const std::optional<Vector2> control2 { control1 ? readPoint(origin) : std::nullopt };
            const std::optional<Vector2> end { control2 ? readPoint(origin) : std::nullopt };
            read = end.has_value();

            if(read)
            {
                appendCubic(contours.back(), *control1, *control2, *end);
                cubicControl = *control2;
                current = *end;
            }
        }
        else if('Q' == type || 'T' == type)
        {
            //A quadratic curve is the cubic whose control points lie two thirds of the way to its own.
            const bool follows { 'Q' == previous || 'T' == previous };
            const std::optional<Vector2> control { 'Q' == type ? readPoint(origin) : std::optional<Vector2>(follows ? 2.0f * current - quadraticControl : current) };
            const std::optional<Vector2> end { control ? readPoint(origin) : std::nullopt };
            read = end.has_value();

            if(read)
            {
                appendCubic(contours.back(), current + 2.0f / 3.0f * (*control - current), *end + 2.0f / 3.0f * (*control - *end), *end);
                quadraticControl = *control;
                current = *end;
            }
        }
        else if('A' == type)
        {
            const std::optional<f32>
                radiusX { readValue() },
                radiusY { radiusX ? readValue() : std::nullopt },
                angle { radiusY ? readValue() : std::nullopt };
            const std::optional<bool> largeArc { angle ? readFlag(data, position) : std::nullopt };
            skipSeparator(data, position);
            const std::optional<bool> sweep { largeArc ? readFlag(data, position) : std::nullopt };
            skipSeparator(data, position);
            const std::optional<Vector2> end { sweep ? readPoint(origin) : std::nullopt };
            read = end.has_value();

            if(read)
            {
                appendArc(contours.back(), current, Vector2(*radiusX, *radiusY), *angle, *largeArc, *sweep, *end);
                current = *end;
            }
        }
        else
        {
            read = false;
        }

        if(!read)
        {
            complete = false;
            break;
        }

        previous = type;
    }

    if(!complete)
        warn(reading._Drawing, "path data that stops making sense is read up to there");

    return contours;
}

void RetroFuturaGUI::SvgReader::appendArc(SvgContour& contour, const Vector2& from, Vector2 radii, const f32 degrees, const bool largeArc, const bool sweep, const Vector2& to)
{
    if(from == to)
        return;

    radii = radii.GetAbsolute();

    if(0.0f == radii._X || 0.0f == radii._Y)
    {
        appendLine(contour, to);
        return;
    }

    //From the end points to the center, as the SVG specification's appendix B.2.4 derives it.
    const f32
        angle { Math::DegreesToRadians(degrees) },
        cosine { std::cos(angle) },
        sine { std::sin(angle) };
    const Vector2 halfway { 0.5f * (from - to) };
    const Vector2 turned { cosine * halfway._X + sine * halfway._Y, -sine * halfway._X + cosine * halfway._Y };

    //Radii too small to reach are scaled up just enough.
    const f32 reach { (turned._X * turned._X) / (radii._X * radii._X) + (turned._Y * turned._Y) / (radii._Y * radii._Y) };
    radii *= 1.0f < reach ? std::sqrt(reach) : 1.0f;

    const f32
        numerator { radii._X * radii._X * radii._Y * radii._Y - radii._X * radii._X * turned._Y * turned._Y - radii._Y * radii._Y * turned._X * turned._X },
        denominator { radii._X * radii._X * turned._Y * turned._Y + radii._Y * radii._Y * turned._X * turned._X };

    if(0.0f == denominator)
    {
        appendLine(contour, to);
        return;
    }

    const f32 factor { (largeArc == sweep ? -1.0f : 1.0f) * std::sqrt(std::max(0.0f, numerator / denominator)) };
    const Vector2 turnedCenter { factor * radii._X * turned._Y / radii._Y, -factor * radii._Y * turned._X / radii._X };
    const Vector2 center
    {
        cosine * turnedCenter._X - sine * turnedCenter._Y + 0.5f * (from._X + to._X),
        sine * turnedCenter._X + cosine * turnedCenter._Y + 0.5f * (from._Y + to._Y)
    };

    const auto angleBetween = [](const Vector2& a, const Vector2& b) { return std::atan2(a._X * b._Y - a._Y * b._X, a.DotProduct(b)); };
    const Vector2
        startDirection { (turned - turnedCenter) / radii },
        endDirection { (-turned - turnedCenter) / radii };
    const f32 startAngle { angleBetween(Vector2(1.0f, 0.0f), startDirection) };
    f32 sweepAngle { angleBetween(startDirection, endDirection) };

    if(!sweep && 0.0f < sweepAngle)
        sweepAngle -= static_cast<f32>(Math::Tau);
    else if(sweep && 0.0f > sweepAngle)
        sweepAngle += static_cast<f32>(Math::Tau);

    //At most a quarter turn per cubic, which follows an ellipse closely.
    const uSize segmentCount { static_cast<uSize>(std::clamp(std::ceil(std::abs(sweepAngle) / static_cast<f32>(Math::Pi * 0.5) - 0.001f), 1.0f, 4.0f)) };
    const f32 step { sweepAngle / static_cast<f32>(segmentCount) };
    const f32 handle { 4.0f / 3.0f * std::tan(0.25f * step) };
    const auto pointAt = [&](const f32 at) { return center + Vector2(cosine * radii._X * std::cos(at) - sine * radii._Y * std::sin(at), sine * radii._X * std::cos(at) + cosine * radii._Y * std::sin(at)); };
    const auto tangentAt = [&](const f32 at) { return Vector2(-cosine * radii._X * std::sin(at) - sine * radii._Y * std::cos(at), -sine * radii._X * std::sin(at) + cosine * radii._Y * std::cos(at)); };

    for(uSize segment { 0 }; segmentCount > segment; ++segment)
    {
        const f32
            first { startAngle + step * static_cast<f32>(segment) },
            second { first + step };
        const Vector2 end { segmentCount == segment + 1 ? to : pointAt(second) };
        appendCubic(contour, pointAt(first) + handle * tangentAt(first), end - handle * tangentAt(second), end);
    }
}

void RetroFuturaGUI::SvgReader::appendLine(SvgContour& contour, const Vector2& end)
{
    contour._Segments.push_back(SvgSegment { ._Type = SvgSegmentType::Line, ._Control1 = Vector2(0.0f), ._Control2 = Vector2(0.0f), ._End = end });
}

void RetroFuturaGUI::SvgReader::appendCubic(SvgContour& contour, const Vector2& control1, const Vector2& control2, const Vector2& end)
{
    contour._Segments.push_back(SvgSegment { ._Type = SvgSegmentType::Cubic, ._Control1 = control1, ._Control2 = control2, ._End = end });
}

RetroFuturaGUI::SvgContour RetroFuturaGUI::SvgReader::rectangleContour(const Vector2& position, const Vector2& size, const Vector2& radii)
{
    const Vector2 far { position + size };
    SvgContour contour { ._Start = Vector2(position._X + radii._X, position._Y), ._Segments = {}, ._Closed = true };

    if(0.0f >= radii._X || 0.0f >= radii._Y)
    {
        appendLine(contour, Vector2(far._X, position._Y));
        appendLine(contour, far);
        appendLine(contour, Vector2(position._X, far._Y));
        return contour;
    }

    const Vector2 handle { _arcControl * radii };
    appendLine(contour, Vector2(far._X - radii._X, position._Y));
    appendCubic(contour, Vector2(far._X - radii._X + handle._X, position._Y), Vector2(far._X, position._Y + radii._Y - handle._Y), Vector2(far._X, position._Y + radii._Y));
    appendLine(contour, Vector2(far._X, far._Y - radii._Y));
    appendCubic(contour, Vector2(far._X, far._Y - radii._Y + handle._Y), Vector2(far._X - radii._X + handle._X, far._Y), Vector2(far._X - radii._X, far._Y));
    appendLine(contour, Vector2(position._X + radii._X, far._Y));
    appendCubic(contour, Vector2(position._X + radii._X - handle._X, far._Y), Vector2(position._X, far._Y - radii._Y + handle._Y), Vector2(position._X, far._Y - radii._Y));
    appendLine(contour, Vector2(position._X, position._Y + radii._Y));
    appendCubic(contour, Vector2(position._X, position._Y + radii._Y - handle._Y), Vector2(position._X + radii._X - handle._X, position._Y), Vector2(position._X + radii._X, position._Y));
    return contour;
}

RetroFuturaGUI::SvgContour RetroFuturaGUI::SvgReader::ellipseContour(const Vector2& center, const Vector2& radii)
{
    const Vector2 handle { _arcControl * radii };
    SvgContour contour { ._Start = Vector2(center._X + radii._X, center._Y), ._Segments = {}, ._Closed = true };
    appendCubic(contour, Vector2(center._X + radii._X, center._Y + handle._Y), Vector2(center._X + handle._X, center._Y + radii._Y), Vector2(center._X, center._Y + radii._Y));
    appendCubic(contour, Vector2(center._X - handle._X, center._Y + radii._Y), Vector2(center._X - radii._X, center._Y + handle._Y), Vector2(center._X - radii._X, center._Y));
    appendCubic(contour, Vector2(center._X - radii._X, center._Y - handle._Y), Vector2(center._X - handle._X, center._Y - radii._Y), Vector2(center._X, center._Y - radii._Y));
    appendCubic(contour, Vector2(center._X + handle._X, center._Y - radii._Y), Vector2(center._X + radii._X, center._Y - handle._Y), Vector2(center._X + radii._X, center._Y));
    return contour;
}

std::vector<RetroFuturaGUI::SvgContour> RetroFuturaGUI::SvgReader::pointsContours(std::string_view points, const bool closed)
{
    std::vector<Vector2> corners {};
    uSize position { 0 };
    skipSpaces(points, position);

    //An odd number at the end has no partner, and is left out.
    while(points.size() > position)
    {
        const std::optional<f32> x { readNumber(points, position) };
        skipSeparator(points, position);
        const std::optional<f32> y { x ? readNumber(points, position) : std::nullopt };
        skipSeparator(points, position);

        if(!y)
            break;

        corners.emplace_back(*x, *y);
    }

    if(2 > corners.size())
        return {};

    SvgContour contour { ._Start = corners.front(), ._Segments = {}, ._Closed = closed };

    for(uSize corner { 1 }; corners.size() > corner; ++corner)
        appendLine(contour, corners[corner]);

    return { contour };
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::SvgReader::transformPoint(const Matrix3& transform, const Vector2& point)
{
    return (transform * Vector3(point, 1.0f)).GetXY();
}

RetroFuturaGUI::Matrix3 RetroFuturaGUI::SvgReader::translation(const Vector2& offset)
{
    return Matrix3(Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(offset._X, offset._Y, 1.0f));
}

RetroFuturaGUI::Matrix3 RetroFuturaGUI::SvgReader::scaling(const Vector2& factors)
{
    return Matrix3(Vector3(factors._X, 0.0f, 0.0f), Vector3(0.0f, factors._Y, 0.0f), Vector3(0.0f, 0.0f, 1.0f));
}

std::optional<f32> RetroFuturaGUI::SvgReader::readNumber(std::string_view text, uSize& position)
{
    const auto isDigit = [&text](const uSize at) { return text.size() > at && std::isdigit(static_cast<unsigned char>(text[at])); };
    uSize end { position };

    if(text.size() > end && ('+' == text[end] || '-' == text[end]))
        ++end;

    const uSize integerStart { end };

    while(isDigit(end))
        ++end;

    bool hasDigits { integerStart != end };

    if(text.size() > end && '.' == text[end])
    {
        const uSize fractionStart { ++end };

        while(isDigit(end))
            ++end;

        hasDigits = hasDigits || fractionStart != end;
    }

    if(!hasDigits)
        return std::nullopt;

    //An exponent counts only with digits, so the e of a unit like em stays with the unit.
    if(text.size() > end && ('e' == text[end] || 'E' == text[end]))
    {
        const uSize exponentDigits { end + 1 + ((text.size() > end + 1 && ('+' == text[end + 1] || '-' == text[end + 1])) ? 1 : 0) };

        if(isDigit(exponentDigits))
        {
            end = exponentDigits;

            while(isDigit(end))
                ++end;
        }
    }

    //from_chars doesn't take a plus sign.
    const uSize first { '+' == text[position] ? position + 1 : position };
    f32 value { 0.0f };
    const std::from_chars_result result { std::from_chars(text.data() + first, text.data() + end, value) };

    if(std::errc() != result.ec || text.data() + end != result.ptr || !std::isfinite(value))
        return std::nullopt;

    position = end;
    return value;
}

std::optional<bool> RetroFuturaGUI::SvgReader::readFlag(std::string_view text, uSize& position)
{
    if(text.size() <= position || ('0' != text[position] && '1' != text[position]))
        return std::nullopt;

    ++position;
    return '1' == text[position - 1];
}

void RetroFuturaGUI::SvgReader::skipSeparator(std::string_view text, uSize& position)
{
    skipSpaces(text, position);

    if(text.size() > position && ',' == text[position])
        ++position;

    skipSpaces(text, position);
}

void RetroFuturaGUI::SvgReader::skipSpaces(std::string_view text, uSize& position)
{
    while(text.size() > position && isSpace(text[position]))
        ++position;
}

bool RetroFuturaGUI::SvgReader::isSpace(const char character)
{
    return ' ' == character || '\t' == character || '\n' == character || '\r' == character || '\f' == character;
}

std::string_view RetroFuturaGUI::SvgReader::trim(std::string_view text)
{
    uSize start { 0 };
    skipSpaces(text, start);
    uSize end { text.size() };

    while(start < end && isSpace(text[end - 1]))
        --end;

    return text.substr(start, end - start);
}

std::string RetroFuturaGUI::SvgReader::toLower(std::string_view text)
{
    std::string lowered { text };

    for(char& character : lowered)
        character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));

    return lowered;
}

std::optional<f32> RetroFuturaGUI::SvgReader::parseLength(std::string_view text, const f32 reference)
{
    const std::string_view trimmed { trim(text) };
    uSize position { 0 };
    const std::optional<f32> number { readNumber(trimmed, position) };

    if(!number)
        return std::nullopt;

    static constexpr std::array<std::pair<std::string_view, f32>, 9> units
    {
        std::pair { "", 1.0f }, std::pair { "px", 1.0f }, std::pair { "pt", 4.0f / 3.0f }, std::pair { "pc", 16.0f },
        std::pair { "mm", 96.0f / 25.4f }, std::pair { "cm", 96.0f / 2.54f }, std::pair { "in", 96.0f },
        std::pair { "em", 16.0f }, std::pair { "ex", 8.0f }
    };

    const std::string unit { toLower(trimmed.substr(position)) };

    if("%" == unit)
        return *number * reference / 100.0f;

    const auto found { std::ranges::find(units, std::string_view(unit), &std::pair<std::string_view, f32>::first) };

    if(units.end() == found)
        return std::nullopt;

    return *number * found->second;
}

const std::array<RetroFuturaGUI::SvgReader::NamedColor, 148> RetroFuturaGUI::SvgReader::_namedColors
{
    NamedColor { ._Name = "aliceblue", ._Rgb = 0xF0F8FF }, NamedColor { ._Name = "antiquewhite", ._Rgb = 0xFAEBD7 },
    NamedColor { ._Name = "aqua", ._Rgb = 0x00FFFF }, NamedColor { ._Name = "aquamarine", ._Rgb = 0x7FFFD4 },
    NamedColor { ._Name = "azure", ._Rgb = 0xF0FFFF }, NamedColor { ._Name = "beige", ._Rgb = 0xF5F5DC },
    NamedColor { ._Name = "bisque", ._Rgb = 0xFFE4C4 }, NamedColor { ._Name = "black", ._Rgb = 0x000000 },
    NamedColor { ._Name = "blanchedalmond", ._Rgb = 0xFFEBCD }, NamedColor { ._Name = "blue", ._Rgb = 0x0000FF },
    NamedColor { ._Name = "blueviolet", ._Rgb = 0x8A2BE2 }, NamedColor { ._Name = "brown", ._Rgb = 0xA52A2A },
    NamedColor { ._Name = "burlywood", ._Rgb = 0xDEB887 }, NamedColor { ._Name = "cadetblue", ._Rgb = 0x5F9EA0 },
    NamedColor { ._Name = "chartreuse", ._Rgb = 0x7FFF00 }, NamedColor { ._Name = "chocolate", ._Rgb = 0xD2691E },
    NamedColor { ._Name = "coral", ._Rgb = 0xFF7F50 }, NamedColor { ._Name = "cornflowerblue", ._Rgb = 0x6495ED },
    NamedColor { ._Name = "cornsilk", ._Rgb = 0xFFF8DC }, NamedColor { ._Name = "crimson", ._Rgb = 0xDC143C },
    NamedColor { ._Name = "cyan", ._Rgb = 0x00FFFF }, NamedColor { ._Name = "darkblue", ._Rgb = 0x00008B },
    NamedColor { ._Name = "darkcyan", ._Rgb = 0x008B8B }, NamedColor { ._Name = "darkgoldenrod", ._Rgb = 0xB8860B },
    NamedColor { ._Name = "darkgray", ._Rgb = 0xA9A9A9 }, NamedColor { ._Name = "darkgreen", ._Rgb = 0x006400 },
    NamedColor { ._Name = "darkgrey", ._Rgb = 0xA9A9A9 }, NamedColor { ._Name = "darkkhaki", ._Rgb = 0xBDB76B },
    NamedColor { ._Name = "darkmagenta", ._Rgb = 0x8B008B }, NamedColor { ._Name = "darkolivegreen", ._Rgb = 0x556B2F },
    NamedColor { ._Name = "darkorange", ._Rgb = 0xFF8C00 }, NamedColor { ._Name = "darkorchid", ._Rgb = 0x9932CC },
    NamedColor { ._Name = "darkred", ._Rgb = 0x8B0000 }, NamedColor { ._Name = "darksalmon", ._Rgb = 0xE9967A },
    NamedColor { ._Name = "darkseagreen", ._Rgb = 0x8FBC8F }, NamedColor { ._Name = "darkslateblue", ._Rgb = 0x483D8B },
    NamedColor { ._Name = "darkslategray", ._Rgb = 0x2F4F4F }, NamedColor { ._Name = "darkslategrey", ._Rgb = 0x2F4F4F },
    NamedColor { ._Name = "darkturquoise", ._Rgb = 0x00CED1 }, NamedColor { ._Name = "darkviolet", ._Rgb = 0x9400D3 },
    NamedColor { ._Name = "deeppink", ._Rgb = 0xFF1493 }, NamedColor { ._Name = "deepskyblue", ._Rgb = 0x00BFFF },
    NamedColor { ._Name = "dimgray", ._Rgb = 0x696969 }, NamedColor { ._Name = "dimgrey", ._Rgb = 0x696969 },
    NamedColor { ._Name = "dodgerblue", ._Rgb = 0x1E90FF }, NamedColor { ._Name = "firebrick", ._Rgb = 0xB22222 },
    NamedColor { ._Name = "floralwhite", ._Rgb = 0xFFFAF0 }, NamedColor { ._Name = "forestgreen", ._Rgb = 0x228B22 },
    NamedColor { ._Name = "fuchsia", ._Rgb = 0xFF00FF }, NamedColor { ._Name = "gainsboro", ._Rgb = 0xDCDCDC },
    NamedColor { ._Name = "ghostwhite", ._Rgb = 0xF8F8FF }, NamedColor { ._Name = "gold", ._Rgb = 0xFFD700 },
    NamedColor { ._Name = "goldenrod", ._Rgb = 0xDAA520 }, NamedColor { ._Name = "gray", ._Rgb = 0x808080 },
    NamedColor { ._Name = "green", ._Rgb = 0x008000 }, NamedColor { ._Name = "greenyellow", ._Rgb = 0xADFF2F },
    NamedColor { ._Name = "grey", ._Rgb = 0x808080 }, NamedColor { ._Name = "honeydew", ._Rgb = 0xF0FFF0 },
    NamedColor { ._Name = "hotpink", ._Rgb = 0xFF69B4 }, NamedColor { ._Name = "indianred", ._Rgb = 0xCD5C5C },
    NamedColor { ._Name = "indigo", ._Rgb = 0x4B0082 }, NamedColor { ._Name = "ivory", ._Rgb = 0xFFFFF0 },
    NamedColor { ._Name = "khaki", ._Rgb = 0xF0E68C }, NamedColor { ._Name = "lavender", ._Rgb = 0xE6E6FA },
    NamedColor { ._Name = "lavenderblush", ._Rgb = 0xFFF0F5 }, NamedColor { ._Name = "lawngreen", ._Rgb = 0x7CFC00 },
    NamedColor { ._Name = "lemonchiffon", ._Rgb = 0xFFFACD }, NamedColor { ._Name = "lightblue", ._Rgb = 0xADD8E6 },
    NamedColor { ._Name = "lightcoral", ._Rgb = 0xF08080 }, NamedColor { ._Name = "lightcyan", ._Rgb = 0xE0FFFF },
    NamedColor { ._Name = "lightgoldenrodyellow", ._Rgb = 0xFAFAD2 }, NamedColor { ._Name = "lightgray", ._Rgb = 0xD3D3D3 },
    NamedColor { ._Name = "lightgreen", ._Rgb = 0x90EE90 }, NamedColor { ._Name = "lightgrey", ._Rgb = 0xD3D3D3 },
    NamedColor { ._Name = "lightpink", ._Rgb = 0xFFB6C1 }, NamedColor { ._Name = "lightsalmon", ._Rgb = 0xFFA07A },
    NamedColor { ._Name = "lightseagreen", ._Rgb = 0x20B2AA }, NamedColor { ._Name = "lightskyblue", ._Rgb = 0x87CEFA },
    NamedColor { ._Name = "lightslategray", ._Rgb = 0x778899 }, NamedColor { ._Name = "lightslategrey", ._Rgb = 0x778899 },
    NamedColor { ._Name = "lightsteelblue", ._Rgb = 0xB0C4DE }, NamedColor { ._Name = "lightyellow", ._Rgb = 0xFFFFE0 },
    NamedColor { ._Name = "lime", ._Rgb = 0x00FF00 }, NamedColor { ._Name = "limegreen", ._Rgb = 0x32CD32 },
    NamedColor { ._Name = "linen", ._Rgb = 0xFAF0E6 }, NamedColor { ._Name = "magenta", ._Rgb = 0xFF00FF },
    NamedColor { ._Name = "maroon", ._Rgb = 0x800000 }, NamedColor { ._Name = "mediumaquamarine", ._Rgb = 0x66CDAA },
    NamedColor { ._Name = "mediumblue", ._Rgb = 0x0000CD }, NamedColor { ._Name = "mediumorchid", ._Rgb = 0xBA55D3 },
    NamedColor { ._Name = "mediumpurple", ._Rgb = 0x9370DB }, NamedColor { ._Name = "mediumseagreen", ._Rgb = 0x3CB371 },
    NamedColor { ._Name = "mediumslateblue", ._Rgb = 0x7B68EE }, NamedColor { ._Name = "mediumspringgreen", ._Rgb = 0x00FA9A },
    NamedColor { ._Name = "mediumturquoise", ._Rgb = 0x48D1CC }, NamedColor { ._Name = "mediumvioletred", ._Rgb = 0xC71585 },
    NamedColor { ._Name = "midnightblue", ._Rgb = 0x191970 }, NamedColor { ._Name = "mintcream", ._Rgb = 0xF5FFFA },
    NamedColor { ._Name = "mistyrose", ._Rgb = 0xFFE4E1 }, NamedColor { ._Name = "moccasin", ._Rgb = 0xFFE4B5 },
    NamedColor { ._Name = "navajowhite", ._Rgb = 0xFFDEAD }, NamedColor { ._Name = "navy", ._Rgb = 0x000080 },
    NamedColor { ._Name = "oldlace", ._Rgb = 0xFDF5E6 }, NamedColor { ._Name = "olive", ._Rgb = 0x808000 },
    NamedColor { ._Name = "olivedrab", ._Rgb = 0x6B8E23 }, NamedColor { ._Name = "orange", ._Rgb = 0xFFA500 },
    NamedColor { ._Name = "orangered", ._Rgb = 0xFF4500 }, NamedColor { ._Name = "orchid", ._Rgb = 0xDA70D6 },
    NamedColor { ._Name = "palegoldenrod", ._Rgb = 0xEEE8AA }, NamedColor { ._Name = "palegreen", ._Rgb = 0x98FB98 },
    NamedColor { ._Name = "paleturquoise", ._Rgb = 0xAFEEEE }, NamedColor { ._Name = "palevioletred", ._Rgb = 0xDB7093 },
    NamedColor { ._Name = "papayawhip", ._Rgb = 0xFFEFD5 }, NamedColor { ._Name = "peachpuff", ._Rgb = 0xFFDAB9 },
    NamedColor { ._Name = "peru", ._Rgb = 0xCD853F }, NamedColor { ._Name = "pink", ._Rgb = 0xFFC0CB },
    NamedColor { ._Name = "plum", ._Rgb = 0xDDA0DD }, NamedColor { ._Name = "powderblue", ._Rgb = 0xB0E0E6 },
    NamedColor { ._Name = "purple", ._Rgb = 0x800080 }, NamedColor { ._Name = "rebeccapurple", ._Rgb = 0x663399 },
    NamedColor { ._Name = "red", ._Rgb = 0xFF0000 }, NamedColor { ._Name = "rosybrown", ._Rgb = 0xBC8F8F },
    NamedColor { ._Name = "royalblue", ._Rgb = 0x4169E1 }, NamedColor { ._Name = "saddlebrown", ._Rgb = 0x8B4513 },
    NamedColor { ._Name = "salmon", ._Rgb = 0xFA8072 }, NamedColor { ._Name = "sandybrown", ._Rgb = 0xF4A460 },
    NamedColor { ._Name = "seagreen", ._Rgb = 0x2E8B57 }, NamedColor { ._Name = "seashell", ._Rgb = 0xFFF5EE },
    NamedColor { ._Name = "sienna", ._Rgb = 0xA0522D }, NamedColor { ._Name = "silver", ._Rgb = 0xC0C0C0 },
    NamedColor { ._Name = "skyblue", ._Rgb = 0x87CEEB }, NamedColor { ._Name = "slateblue", ._Rgb = 0x6A5ACD },
    NamedColor { ._Name = "slategray", ._Rgb = 0x708090 }, NamedColor { ._Name = "slategrey", ._Rgb = 0x708090 },
    NamedColor { ._Name = "snow", ._Rgb = 0xFFFAFA }, NamedColor { ._Name = "springgreen", ._Rgb = 0x00FF7F },
    NamedColor { ._Name = "steelblue", ._Rgb = 0x4682B4 }, NamedColor { ._Name = "tan", ._Rgb = 0xD2B48C },
    NamedColor { ._Name = "teal", ._Rgb = 0x008080 }, NamedColor { ._Name = "thistle", ._Rgb = 0xD8BFD8 },
    NamedColor { ._Name = "tomato", ._Rgb = 0xFF6347 }, NamedColor { ._Name = "turquoise", ._Rgb = 0x40E0D0 },
    NamedColor { ._Name = "violet", ._Rgb = 0xEE82EE }, NamedColor { ._Name = "wheat", ._Rgb = 0xF5DEB3 },
    NamedColor { ._Name = "white", ._Rgb = 0xFFFFFF }, NamedColor { ._Name = "whitesmoke", ._Rgb = 0xF5F5F5 },
    NamedColor { ._Name = "yellow", ._Rgb = 0xFFFF00 }, NamedColor { ._Name = "yellowgreen", ._Rgb = 0x9ACD32 }
};
