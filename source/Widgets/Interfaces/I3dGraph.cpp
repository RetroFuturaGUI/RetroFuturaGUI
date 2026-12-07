#include "I3dGraph.hpp"
#include "GraphHolder.hpp"
#include "Shader.hpp"

RetroFuturaGUI::I3dGraph::I3dGraph(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _hoverText.SetTransitionSettings(&_transitionSettings);
    useSubPartFlavors(_hoverText.GetBackground(), StylePart::HoverTextBackground);
    useSubPartFlavors(_hoverText.GetText(), StylePart::HoverTextText);
    useLabelFont(_hoverText.GetText().GetElement());
}

void RetroFuturaGUI::I3dGraph::SetLabel(const uSize index, std::string_view labelText)
{
    growLabelsTo(index + 1);

    if(index >= _labels.size())
        return;

    _labels[index] = labelText;
}

std::string_view RetroFuturaGUI::I3dGraph::GetLabel(const uSize index) const
{
    if(index >= _labels.size())
        return {};

    return _labels[index];
}

void RetroFuturaGUI::I3dGraph::SetLabelFontFamily(std::string_view fontFamily, const f32 fontSize, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight fontWeight)
{
    _labelFontFamily = fontFamily;
    _labelFontSize = FontManager::ToPixels(fontSize, sizeUnit);
    _labelFontSlant = slant;
    _labelFontWeight = fontWeight;

    for(Text* text : _labelFontTexts)
        applyLabelFont(text);
}

const std::string& RetroFuturaGUI::I3dGraph::GetLabelFontFamily() const
{
    return _labelFontFamily;
}

PlatformBridge::Fonts::Slant RetroFuturaGUI::I3dGraph::GetLabelFontSlant() const
{
    return _labelFontSlant;
}

PlatformBridge::Fonts::Weight RetroFuturaGUI::I3dGraph::GetLabelFontWeight() const
{
    return _labelFontWeight;
}

f32 RetroFuturaGUI::I3dGraph::GetLabelFontSize(const FontSizeUnit sizeUnit) const
{
    return FontManager::FromPixels(_labelFontSize, sizeUnit);
}

RetroFuturaGUI::HoverText& RetroFuturaGUI::I3dGraph::GetHoverText()
{
    return _hoverText;
}

const RetroFuturaGUI::HoverText& RetroFuturaGUI::I3dGraph::GetHoverText() const
{
    return _hoverText;
}

RetroFuturaGUI::GraphHolder* RetroFuturaGUI::I3dGraph::getHolder() const
{
    if(WidgetTypeID::GraphHolder != _parentWidgetTypeID)
        return nullptr;

    return dynamic_cast<GraphHolder*>(_parentWidget);
}

glm::vec3 RetroFuturaGUI::I3dGraph::valueToLayout(const glm::vec3& value) const
{
    const GraphHolder* holder { getHolder() };

    if(!holder)
        return value;

    return holder->valueToLayout(value);
}

bool RetroFuturaGUI::I3dGraph::isInsideBox(const glm::vec3& layoutPoint) const
{
    const GraphHolder* holder { getHolder() };

    if(!holder)
        return true;

    return holder->isInsideBox(layoutPoint);
}

glm::vec3 RetroFuturaGUI::I3dGraph::getAxesMiddle() const
{
    const GraphHolder* holder { getHolder() };

    if(!holder)
        return glm::vec3(0.0f);

    glm::vec3 middle { 0.0f };

    for(const GraphAxis axis : { GraphAxis::X, GraphAxis::Y, GraphAxis::Z })
        middle[static_cast<glm::length_t>(axis)] = (holder->GetAxisMin(axis) + holder->GetAxisMax(axis)) * 0.5f;

    return middle;
}

glm::vec3 RetroFuturaGUI::I3dGraph::toDrawn(const glm::vec3& layoutPoint) const
{
    return glm::vec3(getFrame() * glm::vec4(layoutPoint, 1.0f));
}

std::optional<glm::vec2> RetroFuturaGUI::I3dGraph::drawnToWindow(const glm::vec3& drawnPoint) const
{
    const glm::vec4 clip { _projection.GetProjectionMatrix() * glm::vec4(drawnPoint, 1.0f) };

    if(0.0001f >= clip.w)
        return std::nullopt;

    const glm::vec2 resolution { glm::max(_projection.GetResolution(), glm::vec2(1.0f)) };
    return (glm::vec2(clip) / clip.w * 0.5f + 0.5f) * resolution;
}

f32 RetroFuturaGUI::I3dGraph::getWindowScale(const glm::vec3& drawnPoint) const
{
    const std::optional<glm::vec2>
        center { drawnToWindow(drawnPoint) },
        aside { drawnToWindow(drawnPoint + glm::vec3(1.0f, 0.0f, 0.0f)) };

    if(!center || !aside)
        return 1.0f;

    return glm::distance(*center, *aside);
}

void RetroFuturaGUI::I3dGraph::growLabelsTo(const uSize count)
{
    if(_labels.size() >= count)
        return;

    _labels.resize(count);
}

void RetroFuturaGUI::I3dGraph::useLabelFont(Text& text)
{
    _labelFontTexts.push_back(&text);
    applyLabelFont(&text);
}

void RetroFuturaGUI::I3dGraph::drawUpright(Text& text, const glm::vec3& drawnCenter)
{
    //Placed where the frame puts the point, then drawn without it, so it faces the screen
    const Shader::FrameScope upright { glm::mat4(1.0f), Shader::FrameComposition::Instead };
    text.SetRotation(glm::vec3(0.0f));
    text.SetPosition(drawnCenter);
    text.Draw();
}

void RetroFuturaGUI::I3dGraph::drawHoverText(const std::string& string, const glm::vec3& drawnAnchor, const f32 gap, std::span<const glm::vec4> lineColors)
{
    if(string.empty())
        return;

    Text& hoverText { _hoverText.GetText().GetElement() };

    if(string != hoverText.GetTextUTF8())
    {
        hoverText.SetTextUTF8(string);
        fitClipBox(hoverText);
    }

    // Right of the anchor and above it, upright on the screen
    const f32 glyphSize { hoverText.GetGlyphSize() };
    const glm::vec2 boxSize { hoverText.GetWidth() + _hoverTextPadding * 2.0f, glyphSize * 1.1f + _hoverTextPadding * 2.0f };
    const glm::vec3 boxCenter { drawnAnchor + glm::vec3(gap + boxSize.x * 0.5f, gap + boxSize.y * 0.5f, 1.0f) }; //a pixel nearer, over what it labels

    const Shader::FrameScope upright { glm::mat4(1.0f), Shader::FrameComposition::Instead };
    Background& box { _hoverText.GetBackground() };
    box.SetSize(boxSize);
    box.SetRotation(glm::vec3(0.0f));
    box.SetPosition(boxCenter);
    box.Draw();

    if(_hoverText.IsLineColorEnabled() && !lineColors.empty())
        hoverText.SetColors(lineColors);

    hoverText.SetRotation(glm::vec3(0.0f));
    hoverText.SetPosition(boxCenter + glm::vec3(0.0f, glyphSize * 0.15f, 0.5f));
    hoverText.Draw();
}

void RetroFuturaGUI::I3dGraph::fitClipBox(Text& text)
{
    // Centered text sits around its position with the baseline half a glyph below it - twice the glyph height leaves room for ascenders and descenders
    text.SetParentSize(glm::vec2(text.GetWidth() + 2.0f, text.GetGlyphSize() * 2.0f));
}

void RetroFuturaGUI::I3dGraph::applyLabelFont(Text* text) const
{
    if(!text)
        return;

    if(_labelFontFamily.empty())
        return;

    text->SetFontFamily(_labelFontFamily, _labelFontSize, FontSizeUnit::Pixels, _labelFontSlant, _labelFontWeight);
    const std::string content { text->GetTextUTF8() };
    text->SetTextUTF8(content);
    fitClipBox(*text);
}