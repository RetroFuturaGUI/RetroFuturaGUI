#pragma once
#include "IncludeHelper.hpp"
#include "StylingManager.hpp"
#include "ShaderLayers.hpp"
#include "Outline.hpp"
#include "Signal.hpp"
#include "Text.hpp"
#include <array>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief What changed in a WidgetText, for its owning widget's hook
    enum class WidgetTextChange : u32
    {
        String,
        Font,
        Padding,
        Alignment,
        Flow,
        LetterSpacing
    };

    /// @brief A widget's text: its string, font, colors per state and effects. The widget owns it and hands it out through
    ///        GetText(), so it is used as button.GetText().SetString("OK", false) or button.GetText().SetColors(...)
    class WidgetText final
    {
    public:
        /// @param changeHook What the owning widget does when the string, font, padding, alignment or flow change, before OnTextChange fires: lay itself out again, say, or keep its caret in place
        /// @param follower A second text taking the same font, alignment and padding: a text box's placeholder
        explicit WidgetText(Projection* projection, std::function<void(WidgetTextChange)> changeHook = {}, WidgetText* follower = nullptr);
        WidgetText() = delete;
        WidgetText(const WidgetText&) = delete;
        WidgetText(WidgetText&&) = delete;
        ~WidgetText() = default;
        auto operator =(const WidgetText&) = delete;
        auto operator =(WidgetText&&) = delete;

    //String
        /// @brief Sets the string (UTF-8)
        void SetString(std::string_view string, const bool emitSignal);

        /// @brief Returns the string (in UTF-8)
        const std::string& GetString() const;

        /// @brief Returns the string (UTF-8) as a null-terminated array. It stays valid until the string changes
        const char* GetCString() const;

        /// @brief Connects a slot to be called when the string changes
        /// @param async If true, the slot is invoked asynchronously
        void Connect_OnTextChange(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnTextChange slot
        void Disconnect_OnTextChange(const typename Signal<>::Slot& slot);

    //Layout
        /// @brief Sets the font family, size and style, loading it if necessary. All four win over every flavor; ResetSetting
        ///        leaves any of them to the flavors again
        /// @bechaml group FontFamily FontSize FontUnit FontSlant FontWeight
        /// @bechaml default sizeUnit=Pixels slant=Roman fontWeight=Normal
        void SetFontFamily(std::string_view fontFamily, const f32 fontSize, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight fontWeight);

        /// @brief Returns the font family that shows, whether it's its own, a flavor's or the widget's built-in one. Empty while none is known
        const std::string& GetFontFamily() const;

        /// @brief Sets the font size alone, over every flavor, so the family, slant and weight can still come from a flavor
        /// @bechaml group FontSize FontUnit
        /// @bechaml default sizeUnit=Pixels
        void SetFontSize(const f32 fontSize, const FontSizeUnit sizeUnit);

        /// @brief Sets the slant alone, over every flavor
        void SetFontSlant(const PlatformBridge::Fonts::Slant slant);

        /// @brief Returns the slant that shows, whether it's its own, a flavor's, or Roman
        PlatformBridge::Fonts::Slant GetFontSlant() const;

        /// @brief Sets the weight alone, over every flavor
        void SetFontWeight(const PlatformBridge::Fonts::Weight fontWeight);

        /// @brief Returns the weight that shows, whether it's its own, a flavor's, or Normal
        PlatformBridge::Fonts::Weight GetFontWeight() const;

        /// @brief Returns the font size in the given unit
        f32 GetFontSize(const FontSizeUnit sizeUnit) const;

        /// @brief Sets the horizontal alignment
        void SetAlignment(const TextAlignment alignment);

        /// @brief Returns the horizontal alignment that shows: its own, a flavor's, or Left.
        TextAlignment GetAlignment() const;

        /// @brief Sets how the lines run: horizontally (default), or vertically, laid out left to right or right to left. Each line break starts the next column
        void SetFlow(const TextFlow textFlow);

        /// @brief Returns how the lines run as it shows: its own flow, a flavor's, or Horizontal
        TextFlow GetFlow() const;

        /// @brief Sets whether a line too wide for the widget breaks onto the next: after its last space that fits, or inside a
        ///        word longer than the whole line. Off by default. Lines running across only
        /// @bechaml setter
        /// @bechaml name WordWrap
        void EnableWordWrap(const bool enable);

        /// @brief Returns whether lines too wide for the widget break onto the next
        bool IsWordWrapEnabled() const;

        /// @brief Sets the padding applied around the text
        void SetPadding(const f32 padding);

        /// @brief Returns the padding applied around the text
        f32 GetPadding() const;

        /// @brief Sets the room added between letters, in pixels, over every flavor; below 0 moves them closer. It goes between
        ///        clusters, so marks stay on their letters, and none follows a line's last letter. 0 by default
        void SetLetterSpacing(const f32 pixels);

        /// @brief Returns the room added between letters, in pixels
        f32 GetLetterSpacing() const;

        /// @brief Returns the rendered width of the string (pixels)
        f32 GetWidth() const;

    //Fill
        /// @brief Sets the colors for the given color state, which win over every flavor. One for a solid fill, the stops
        ///        for a gradient. No colors leave the state to the widget's flavors, .default and the built-in look; a state none
        ///        of them sets, such as Selected, shows the Enabled colors. A widget that can't be selected, like a Label, never shows Selected
        void SetColors(std::span<const Vector4> colors, const ColorState state);

        /// @brief Returns the colors set on the text itself for the given color state, empty when unset
        const std::vector<Vector4>& GetColors(const ColorState state) const;

        /// @brief Leaves a setting to the widget's flavors, .default and the text's default (colors: set none instead)
        void ResetSetting(const StyleSetting setting);

        /// @brief Returns the colors shown in the state: the text's own, else its flavors', .default's or the built-in ones
        const std::vector<Vector4>& GetShownColors(const ColorState state) const;

        /// @brief Sets the built-in colors for a state: the widget type's own look, which everything else overrides. Called by
        ///        the widget that owns the text, which alone holds a StyleKey
        void SetBuiltInColors(const StyleKey& key, std::span<const Vector4> colors, const ColorState state);

        /// @brief Set the text's built-in font, alignment and padding, which its own settings, its widget's flavors and scopes
        ///        override. For the widget's own look (IWidget::styleKey)
        void SetBuiltInFontFamily(const StyleKey& key, std::string_view fontFamily, const f32 fontSize, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight fontWeight);
        void SetBuiltInAlignment(const StyleKey& key, const TextAlignment alignment);
        void SetBuiltInPadding(const StyleKey& key, const f32 padding);

        /// @brief Sets the fill type (solid, linear shift, radial or hue star gradient). A gradient runs across the whole text
        void SetFillType(const FillType fillType);

        /// @brief Returns the fill type that shows
        FillType GetFillType() const;

        /// @brief Sets the offset applied to the gradient's start position
        void SetGradientOffset(const f32 gradientOffset);

        /// @brief Returns the gradient's offset
        f32 GetGradientOffset() const;

        /// @brief Sets the speed at which the gradient animates over time
        void SetGradientAnimationSpeed(const f32 animationSpeed);

        /// @brief Returns the speed at which the gradient animates
        f32 GetGradientAnimationSpeed() const;

        /// @brief Sets the angle of the linear shift (degrees)
        void SetGradientDegree(const f32 degree);

        /// @brief Returns the angle of the linear shift (degrees)
        f32 GetGradientDegree() const;

        /// @brief Sets the speed at which the gradient rotates over time (degrees per second)
        void SetGradientRotationSpeed(const f32 rotationSpeed);

        /// @brief Returns the speed at which the gradient rotates (degrees per second)
        f32 GetGradientRotationSpeed() const;

        /// @brief Sets how far emoji take on the fill color, from 0, their own colors (default), to 1. The raster, fog, glass and mask apply to them either way
        void SetColorGlyphTint(const f32 tint);

        /// @brief Returns how far emoji take on the fill color, from 0 to 1
        f32 GetColorGlyphTint() const;

    //Glass and image
        /// @brief Sets the window-wide backdrop the glass shows, which turns the glass on. 0 turns it off
        /// @bechaml internal
        void SetWindowBackgroundImageTextureID(const u32 textureID);

        /// @brief Sets the backdrop the glass shows from the image file at path (UTF-8), loaded through ResourceManager when it
        ///        isn't yet, which turns the glass on. A file that can't be read turns it off. See SetWindowBackgroundImageTextureID
        void SetWindowBackgroundImage(std::string_view path);

        /// @brief Returns the backdrop the glass shows, 0 while the glass is off
        u32 GetWindowBackgroundImageTextureID() const;

        /// @brief Sets the noise the glass is made of. How big its cells are, how far it shifts the window behind, its smoothing and seed
        void SetGlassNoise(const GlassNoise& noise);

        /// @brief Returns the noise the glass is made of
        const GlassNoise& GetGlassNoise() const;

        /// @brief Sets an image shown inside the glyphs, stretched across the whole text behind its fill. The colors' alpha decides how much of it shows: 0 shows the image alone. 0 shows no image
        ///        It wins over a flavor's image (FlavorPart::SetImage, a picture's path; SVGs don't show on text)
        /// @note The text only borrows the texture. A video's texture changes only while its VideoPlayback is updated, and gets a new ID when its picture size changes, so pass its current ID again then
        /// @bechaml internal
        void SetImageTextureID(const u32 textureID);

        /// @brief Returns the image shown inside the glyphs, whether it's its own, a flavor's, or 0 for none
        u32 GetImageTextureID() const;

        /// @brief Sets the image shown inside the glyphs from the image file at path (UTF-8), loaded through ResourceManager
        ///        when it isn't yet. A file that can't be read shows no image. See SetImageTextureID
        void SetImage(std::string_view path);

        /// @brief Sets how far the image stays clear of the text's edges, per side in pixels
        void SetImagePadding(const f32 padding);

        /// @brief Returns how far the image stays clear of the text's edges, per side in pixels
        f32 GetImagePadding() const;

        /// @brief Sets how the image is laid across the text Stretched by default, or keeping its proportions while filling the text (cropped) or fitting into it
        void SetImageFit(const ImageFit fit);

        /// @brief Returns how the image is laid across the text
        ImageFit GetImageFit() const;

    //Mask
        /// @brief Sets a grayscale mask laid across the text, its red channel, the gray as transparency or as shading (SetMaskMode). A shading mask of bright and dark bands over a metal image gives chrome text. 0 shows no mask
        /// @bechaml internal
        void SetMaskTextureID(const u32 textureID);

        /// @brief Returns the mask laid across the text, 0 for none
        u32 GetMaskTextureID() const;

        /// @brief Sets the mask from the image file at path (UTF-8), loaded through ResourceManager when it isn't yet. A chrome
        ///        mask's bands with MaskMode Shade over a metal image make chrome text. A file that can't be read shows no mask.
        ///        See SetMaskTextureID
        void SetMask(std::string_view path);

        /// @brief Sets what the mask does. Make the text see-through (Alpha, the default) or shade it (Shade).
        void SetMaskMode(const MaskMode mode);

        /// @brief Returns what the mask does
        MaskMode GetMaskMode() const;

        /// @brief Sets how the mask is laid across the text. Stretched (default) or keeping its proportions
        void SetMaskFit(const ImageFit fit);

        /// @brief Returns how the mask is laid across the text
        ImageFit GetMaskFit() const;

        /// @brief Sets what the mask is laid over. The whole text (default) or each line on its own, so a chrome mask shades every line of a multiline text as it would a one-line logo
        void SetMaskSpan(const MaskSpan maskSpan);

        /// @brief Returns what the mask is laid over
        MaskSpan GetMaskSpan() const;

    //Raster
        /// @brief Sets which pattern the raster draws
        void SetRasterPattern(const RasterPattern rasterPattern);

        /// @brief Returns which pattern the raster draws
        RasterPattern GetRasterPattern() const;

        /// @brief Sets the raster's primary color. The dots, one of the two square colors, every other stripe, or the grid's lines
        ///        across the raster degree
        void SetPrimaryRasterColor(const Vector4& color);

        /// @brief Returns the raster's primary color
        const Vector4& GetPrimaryRasterColor() const;

        /// @brief Sets the raster's secondary color. The other square color, the stripes between the primary ones, or the grid's
        ///        lines along the raster degree
        void SetSecondaryRasterColor(const Vector4& color);

        /// @brief Returns the raster's secondary color
        const Vector4& GetSecondaryRasterColor() const;

        /// @brief Sets the gap, in pixels, between the widest raster elements: each element sits centered in a grid cell as large as
        ///        the largest width plus this gap, so 0 lets the widest elements touch while narrower ones keep more room. The
        ///        elements keep their size; a larger largest width spreads the grid with it
        void SetRasterSpacing(const f32 spacing);

        /// @brief Returns the gap, in pixels, between the widest raster elements
        f32 GetRasterSpacing() const;

        /// @brief Sets the direction (in degrees) along which the raster's widths are sampled and along which it animates
        void SetRasterDegree(const f32 degree);

        /// @brief Returns the raster's direction (degrees)
        f32 GetRasterDegree() const;

        /// @brief Sets the raster's width curve, in pixels, sampled across the text. Turns the raster on when non-empty.
        void SetPrimaryRasterWidthTransfer(std::span<const f32> widthTransfer);

        /// @brief Returns the raster's width curve, in pixels. Empty while the raster is off
        std::span<const f32> GetPrimaryRasterWidthTransfer() const;

        /// @brief Sets how far each of the raster's dots stays opaque before fading out
        void SetDotTransparencyTransfer(const f32 transparencyTransfer);

        /// @brief Returns how far each of the raster's dots stays opaque before fading out
        f32 GetDotTransparencyTransfer() const;

        /// @brief Sets the speed at which the raster animates
        void SetRasterAnimationSpeed(const f32 animationSpeed);

        /// @brief Returns the speed at which the raster animates
        f32 GetRasterAnimationSpeed() const;

    //Fog
        /// @brief Sets the overall opacity of the fog
        void SetFogAlpha(const f32 alpha);

        /// @brief Returns the overall opacity of the fog
        f32 GetFogAlpha() const;

        /// @brief Sets the speed at which the fog drifts over time
        void SetFogSpeed(const f32 speed);

        /// @brief Returns the speed at which the fog drifts
        f32 GetFogSpeed() const;

        /// @brief Sets the per-octave density/weight curve driving the fog. Turns the fog on when non-empty
        void SetFogDensity(std::span<const f32> density);

        /// @brief Returns the fog's density curve. Empty while the fog is off
        std::span<const f32> GetFogDensity() const;

        /// @brief Sets the coverage threshold above which the fog appears
        void SetFogClearing(const f32 clearing);

        /// @brief Returns the coverage threshold above which the fog appears
        f32 GetFogClearing() const;

        /// @brief Sets the noise the fog is made of. How big its cloud and shading cells are, its smoothing and seed
        void SetFogNoise(const FogNoise& noise);

        /// @brief Returns the noise the fog is made of
        const FogNoise& GetFogNoise() const;

    //Outline
        /// @brief Returns the outline around the glyphs, to style it: GetOutline().SetWidth(...)
        Outline& GetOutline();
        const Outline& GetOutline() const;

        /// @brief Returns the text's drop shadow, to style it: GetDropShadow().Show(true). Colors per state, following the text's
        DropShadow& GetDropShadow();
        const DropShadow& GetDropShadow() const;

        /// @brief Returns the text's glow, to style it: GetGlow().Show(true). Colors per state, following the text's
        Glow& GetGlow();
        const Glow& GetGlow() const;

        /// @brief Returns the text's inner glow, to style it: GetInnerGlow().Show(true). Colors per state, following the text's.
        ///        Set off with SetDistance in a dark color, it is an inner shadow
        InnerGlow& GetInnerGlow();
        const InnerGlow& GetInnerGlow() const;

    //Glyph jitter
        /// @brief Sets how the glyphs jitter in a color state, over every flavor: GlyphJitter's modes, axes, ranges and
        ///        interval. Enabled, Disabled, Hover and Clicked; a state none of the layers sets shows Enabled's, and so do
        ///        Selected and Invalid. Off by default. A change takes effect at the next pose
        void SetGlyphJitter(const GlyphJitter& jitter, const ColorState state);

        /// @brief Returns the glyph jitter set on the text itself for a color state, none when unset
        const std::optional<GlyphJitter>& GetGlyphJitter(const ColorState state) const;

    //Glyph pulse
        /// @brief Returns the text's glyph pulse, which changes each glyph's size, turn, color and glow by a bound value.
        ///        GetGlyphPulse().SetData(values). The same in every color state
        GlyphPulse& GetGlyphPulse();
        const GlyphPulse& GetGlyphPulse() const;

    //Called by the owning widget
        /// @brief Draws the text
        void Draw();

        /// @brief Sets the area the text lays itself out in. Called by the widget as it is laid out
        /// @bechaml internal
        void SetSize(const Vector2& size);

        /// @brief Places the text. Called by the widget as it is laid out
        /// @bechaml internal
        void SetPosition(const Vector3& position);

        /// @brief Shows the colors of the given state. Called by the widget when it is hovered, pressed, selected, enabled or disabled.
        /// @bechaml internal
        void SetColorState(const ColorState state);

        /// @brief Has the colors move to new values over the widget's transitions
        /// @bechaml internal
        void SetTransitionSettings(const TransitionSettings* settings);

        /// @brief Emits OnTextChange for text the widget changed through GetElement
        void EmitChange();

        /// @brief Returns the drawn text, for the widget's layout and editing
        /// @bechaml internal
        Text& GetElement();
        const Text& GetElement() const;

    private:
        /// @brief The colors of one text part, per color state
        struct StateColors
        {
            std::vector<Vector4>
                _Enabled {},
                _Disabled {},
                _Clicked {},
                _Selected {},
                _Hover {},
                _Invalid {};
        };

        static std::vector<Vector4>& colorsOf(StateColors& colors, const ColorState state);
        static const std::vector<Vector4>& colorsOf(const StateColors& colors, const ColorState state);

        friend class IWidget; //makes it one of its styled parts

        /// @brief Has the text take unset values from the widget's flavors
        void setStyleSource(const std::vector<u32>* flavors, const StylePart part);

        /// @brief Shows the Invalid colors, where the text has any, while its widget is invalid
        void setInvalid(const bool isInvalid);

        /// @brief The colors a state has through the layers, nullptr when none of them sets it (no Enabled fallback)
        const std::vector<Vector4>* findColors(const ColorState state) const;

        /// @brief The state whose colors the text shows: Invalid while its widget is invalid and the text has colors for it
        ///        (Disabled still wins), else the state its widget handed it
        ColorState getShownState() const;

        /// @brief Takes the colors again when the flavors changed since it last did. Called first in Draw
        void followStyles();

        /// @brief Hands the text the shader settings and the image whose value through the layers changed
        void setShader();

        /// @brief Hands the text the font, alignment, padding, flow, emoji tint and mask span whose value through the layers changed
        void setLayout();

        /// @brief Hands the text the font when any of its four settings changed and a family is known, then tells the widget
        void layoutFont();

        /// @brief Hands the text and the follower the alignment when it changed
        void layoutAlignment();

        /// @brief Hands the text and the follower the padding when it changed, then tells the widget
        void layoutPadding();

        /// @brief Hands the text and the follower the letter spacing when it changed, then tells the widget
        void layoutLetterSpacing();

        /// @brief The widget's flavors, empty for a text no flavor styles
        std::span<const u32> getFlavors() const;

        /// @brief The texture a flavor's image path shows on text: nothing when it sets no image, 0 for none or a picture that didn't load
        static std::optional<u32> imageTextureOf(const FlavorPart& part);

        /// @brief Has the text's outline, drop shadow, glow and inner glow take their values through the layers again
        void restyleEffects();

        /// @brief Hands the text and its outline the colors of the current state
        void setColors();

        /// @brief The color state whose glyph jitter shows: the widget's, Selected and Invalid as Enabled
        static ColorState jitterStateOf(const ColorState state);

        /// @brief The glyph jitter a state has through the layers, nullptr when none of them sets it (no Enabled fallback)
        const GlyphJitter* findGlyphJitter(const ColorState state) const;

        /// @brief Hands the text the glyph jitter of the current state, or none
        void setGlyphJitter();

        /// @brief Tells the widget what changed, if it asked to know
        void notifyChange(const WidgetTextChange change);

        Text _text;
        StateColors
            _colors {}, //its own
            _builtInColors { ._Enabled = { Vector4(1.0f) }, ._Disabled = { Vector4(0.5f, 0.5f, 0.5f, 1.0f) }, ._Clicked = { Vector4(1.0f) }, ._Selected = {}, ._Hover = { Vector4(1.0f) }, ._Invalid = {} };
        const std::vector<u32>* _flavors { nullptr }; //the widget's flavors; nullptr for a text no flavor styles
        StylePart _stylePart { StylePart::Text }; //which of a flavor's parts it takes its values from: Text, Placeholder, Preview, HoverTextText
        u32 _styleGeneration { 0 }; //the StylingManager's generation the colors were last taken at
        ShaderLayers _shader {};
        Outline _outline; //goes around _text, so it is declared after it
        ColorState _colorState { ColorState::Enabled };
        bool _isInvalid { false }; //its widget's, handed over by the widget
        LayeredSetting<u32> _imageTextureID {};
        LayeredSetting<std::string> _fontFamily {};
        LayeredSetting<f32>
            _fontSize {}, //in pixels
            _padding {},
            _letterSpacing {}, //in pixels
            _colorGlyphTint {};
        LayeredSetting<PlatformBridge::Fonts::Slant> _fontSlant {};
        LayeredSetting<PlatformBridge::Fonts::Weight> _fontWeight {};
        LayeredSetting<TextAlignment> _alignment {};
        LayeredSetting<TextFlow> _flow {};
        LayeredSetting<MaskSpan> _maskSpan {};
        std::array<std::optional<GlyphJitter>, ColorStateCount> _glyphJitters {};
        inline static const GlyphJitter _noGlyphJitter {};
        static constexpr f32 _defaultFontSize { 16.0f }; //what a text shows without a size, in pixels
        inline static const std::string _noFontFamily {}; //what GetFontFamily returns while no family is known
        std::function<void(WidgetTextChange)> _changeHook {};
        WidgetText* _follower { nullptr };
        Signal<>
            _onTextChange,
            _onTextChangeAsync;
    };
}