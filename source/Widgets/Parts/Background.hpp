#pragma once
#include "IncludeHelper.hpp"
#include <array>
#include <functional>
#include <memory>
#include <span>
#include <vector>
#include "Plane.hpp"
#include "ShadowRectangle.hpp"
#include "GlowRectangle.hpp"
#include "InnerGlowRectangle.hpp"
#include "SvgTexture.hpp"
#include "Texture.hpp"
#include "IWidgetDecoration.hpp"

namespace RetroFuturaGUI
{
    class Border;

    /// @brief What a background tells its owning widget, for a layout that depends on it
    struct BackgroundHooks
    {
        std::function<void()> _OnCornerRadiiChange {};
    };

    /// @brief A widget's background: a filled or gradient rectangle with optional raster, fog, glass, mask and image. The widget
    ///        owns it and hands it out through GetBackground(), so it is styled as button.GetBackground().SetColors(...)
    class Background final : public IWidgetDecoration
    {
        friend class IWidget; //sets the inset of the widget's border gap
        friend class Border; //draws the glow over itself when it may cover the border
        friend class Window; //cuts its content to the fill as it is drawn

    public:
        explicit Background(Projection* projection, BackgroundHooks hooks = {});
        Background() = delete;
        Background(const Background&) = delete;
        Background(Background&&) = delete;
        ~Background() = default;
        auto operator =(const Background&) = delete;
        auto operator =(Background&&) = delete;

        /// @brief Draws the fill, then an SVG image over it
        void Draw() override;

        /// @brief Sizes the background.
        /// @bechaml internal
        void SetSize(const glm::vec2& size) override;

        /// @brief Places the background
        /// @bechaml internal
        void SetPosition(const glm::vec3& position) override;

        /// @brief Turns the background
        /// @bechaml internal
        void SetRotation(const glm::vec3& rotation) override;

        /// @brief Returns the background's size
        glm::vec2 GetSize() const override;

        /// @brief Returns the background's position
        glm::vec3 GetPosition() const override;

        /// @brief Returns the background's rotation
        glm::vec3 GetRotation() const override;

        /// @brief Has the colors and corner radii move to new values over the owning widget's transitions.
        /// @bechaml internal
        void SetTransitionSettings(const TransitionSettings* settings);

        /// @brief Returns the drop shadow of the background: GetDropShadow().Show(true). Drawn just behind it
        DropShadow& GetDropShadow();
        const DropShadow& GetDropShadow() const;

        /// @brief Returns the glow around the background: GetGlow().Show(true). Under the border unless EnableGlowOverBorder
        Glow& GetGlow();
        const Glow& GetGlow() const;

        /// @brief Returns the light inside the background, fading in from its edges, drawn over it: GetInnerGlow().Show(true). Set off
        ///        with SetDistance in a dark color, it is an inner shadow
        InnerGlow& GetInnerGlow();
        const InnerGlow& GetInnerGlow() const;

        /// @brief Sets whether the glow is drawn over the widget's border, or under it, showing in the gap between them and
        ///        outside the widget. Off by default. Works where the widget links its border and background (the widgets with
        ///        SetBorderGap); elsewhere the glow stays under the border
        void EnableGlowOverBorder(const bool enable);
        bool IsGlowOverBorderEnabled() const;

        /// @brief Sets the offset applied to the background gradient's start position.
        void SetGradientOffset(const f32 gradientOffset);

        /// @brief Returns the offset applied to the background gradient's start position
        f32 GetGradientOffset() const;

        /// @brief Sets the speed at which the background gradient animates over time.
        void SetGradientAnimationSpeed(const f32 animationSpeed);

        /// @brief Returns the speed at which the background gradient animates over time
        f32 GetGradientAnimationSpeed() const;

        /// @brief Sets the angle of the background's linear gradient, in degrees.
        void SetGradientDegree(const f32 degree);

        /// @brief Returns the angle of the background's linear gradient, in degrees
        f32 GetGradientDegree() const;

        /// @brief Sets the speed at which the background gradient rotates over time.
        void SetGradientRotationSpeed(const f32 rotationSpeed);

        /// @brief Returns the speed at which the background gradient rotates over time
        f32 GetGradientRotationSpeed() const;

        /// @brief Sets the texture ID sampled for the background's glass-effect-with-image shader feature. 0 turns the glass off.
        /// @bechaml internal
        void SetWindowImageTextureID(const u32 textureID);

        /// @brief Returns the texture ID sampled for the background's glass, 0 while the glass is off
        u32 GetWindowImageTextureID() const;

        /// @brief Sets the noise the glass is made of. How big its cells are, how far it shifts the window behind, its smoothing and seed
        void SetGlassNoise(const GlassNoise& noise);

        /// @brief Returns the noise the glass is made of
        const GlassNoise& GetGlassNoise() const;

        /// @brief Pixelates what was drawn behind, before this draws, in square blocks this many pixels wide, under the fill.
        ///        The fill's alpha decides how much of it shows. It takes the glass's place where both are on. 0 turns it off
        void SetPixelateBlockSize(const f32 blockSize);

        /// @brief Returns how many pixels wide the blocks are that what was drawn behind is pixelated in, 0 while off
        f32 GetPixelateBlockSize() const;

        /// @brief Shows what was drawn behind, before this draws, as on a CRT screen. Red and blue pulled apart sideways and
        ///        dark horizontal scanlines, under the fill. Never pixelated: where both are on, it takes the pixelation's place
        void SetCrtEffect(const CrtEffect& crtEffect);

        /// @brief Returns how what was drawn behind is shown as on a CRT screen
        const CrtEffect& GetCrtEffect() const;

        /// @brief Sets which pattern the background's raster draws. Dotted (the default), Checkered, Striped or Grid.
        void SetRasterPattern(const RasterPattern rasterPattern);

        /// @brief Returns which pattern the background's raster draws
        RasterPattern GetRasterPattern() const;

        /// @brief Sets the background's raster's primary color. The dots, one of the two square colors, every other stripe, or the grid's
        ///        lines across the raster degree
        void SetPrimaryRasterColor(const glm::vec4& color);

        /// @brief Returns the background's raster's primary color
        const glm::vec4& GetPrimaryRasterColor() const;

        /// @brief Sets the background's raster's secondary color. The other square color, the stripes between the primary ones, or the
        ///        grid's lines along the raster degree
        void SetSecondaryRasterColor(const glm::vec4& color);

        /// @brief Returns the background's raster's secondary color
        const glm::vec4& GetSecondaryRasterColor() const;

        /// @brief Sets the gap, in pixels, between the widest raster elements: each element sits centered in a grid cell as large as
        ///        the largest width plus this gap, so 0 lets the widest elements touch while narrower ones keep more room. The
        ///        elements keep their size. A larger largest width spreads the grid with it
        void SetRasterSpacing(const f32 spacing);

        /// @brief Returns the gap, in pixels, between the widest raster elements
        f32 GetRasterSpacing() const;

        /// @brief Sets the direction, in degrees, along which the background's raster widths/animation transfer.
        void SetRasterDegree(const f32 degree);

        /// @brief Returns the direction, in degrees, along which the background's raster widths/animation transfer
        f32 GetRasterDegree() const;

        /// @brief Sets the per-position dot width curve, in pixels (each value is a dot's full width across), for the background's Dotted raster pattern. Enables the Raster shader feature when non-empty.
        void SetPrimaryRasterWidthTransfer(std::span<const f32> widthTransfer);

        /// @brief Returns the per-position dot width curve, in pixels, of the background's Dotted raster pattern
        std::span<const f32> GetPrimaryRasterWidthTransfer() const;

        /// @brief Sets how far each background dot's opacity reaches from its center before fading to transparent.
        void SetDotTransparencyTransfer(const f32 transparencyTransfer);

        /// @brief Returns how far each background dot's opacity reaches from its center before fading to transparent
        f32 GetDotTransparencyTransfer() const;

        /// @brief Sets the speed at which the background's raster pattern animates.
        void SetRasterAnimationSpeed(const f32 animationSpeed);

        /// @brief Returns the speed at which the background's raster pattern animates in every state. A state's own speed isn't included
        f32 GetRasterAnimationSpeed() const;

        /// @brief Sets the raster's speed in one color state, which wins over the speed for every state: SetRasterAnimationSpeed(-6.0f,
        ///        ColorState::Hover) moves the dots only while the widget is hovered. When the state ends, they go back to where they started.
        void SetRasterAnimationSpeed(const f32 animationSpeed, const ColorState state);

        /// @brief Sets the overall opacity of the background's FogEffect shader feature.
        void SetFogAlpha(const f32 alpha);

        /// @brief Returns the overall opacity of the background's fog
        f32 GetFogAlpha() const;

        /// @brief Sets the speed at which the background's fog drifts over time.
        void SetFogSpeed(const f32 speed);

        /// @brief Returns the speed at which the background's fog drifts over time
        f32 GetFogSpeed() const;

        /// @brief Sets the per-octave density/weight curve driving the background's fog. Enables the FogEffect shader feature when non-empty.
        void SetFogDensity(std::span<const f32> density);

        /// @brief Returns the per-octave density/weight curve driving the background's fog
        std::span<const f32> GetFogDensity() const;

        /// @brief Sets the coverage threshold above which the background's fog appears; higher values carve larger clear gaps out of the cloud.
        void SetFogClearing(const f32 clearing);

        /// @brief Returns the coverage threshold above which the background's fog appears
        f32 GetFogClearing() const;

        /// @brief Sets the noise the fog is made of. How big its cloud and shading cells are, its smoothing and seed
        void SetFogNoise(const FogNoise& noise);

        /// @brief Returns the noise the fog is made of
        const FogNoise& GetFogNoise() const;

        /// @brief Shows an image file (UTF-8) on the background. A picture (png, jpg, ...) sits behind the fill, and comes from
        ///        ResourceManager, which keeps it until ResourceManager::Free. An SVG sits over the fill as an SvgTexture of the
        ///        background's own, so SetImagePathFill can recolor its paths
        void SetImage(std::string_view imagePath);
        /// @brief Returns the raster image texture ID, or 0 when the background has no raster image.
        u32 GetImageTextureID() const;

        /// @brief Sets how far the background image stays clear of the widget's edges
        void SetImagePadding(const f32 padding);

        /// @brief Returns how far the background image stays clear of the widget's edges
        f32 GetImagePadding() const;

        /// @brief Sets how the background image is laid over the widget: stretched (default), cropped or fitting into it.
        void SetImageFit(const ImageFit fit);

        /// @brief Returns how the background image is laid over the widget
        ImageFit GetImageFit() const;

        /// @brief Sets a grayscale mask laid over the background, its red channel the gray: as transparency or as shading
        ///        (SetMaskMode). 0 shows no mask
        /// @bechaml internal
        void SetMaskTextureID(const u32 textureID);

        /// @brief Returns the background's mask, 0 for none
        u32 GetMaskTextureID() const;

        /// @brief Sets what the background mask does: make the background transparent/Alpha (default) or shade it (Shade).
        void SetMaskMode(const MaskMode mode);

        /// @brief Returns what the background mask does: make the background transparent (Alpha) or shade it (Shade)
        MaskMode GetMaskMode() const;

        /// @brief Sets how the background mask is laid over the widget: stretched (default) or keeping its proportions.
        void SetMaskFit(const ImageFit fit);

        /// @brief Returns how the background mask is laid over the widget
        ImageFit GetMaskFit() const;

        /// @brief Sets or replaces the color override of a named path in an SVG background image. Does nothing for a picture.
        void SetImagePathFill(std::string_view name, const SvgPathFill& fill);

        /// @brief Gives a named path in an SVG background image its own color back.
        void ClearImagePathFill(std::string_view name);

        /// @brief Returns the background colors configured for the given color state.
        const std::vector<glm::vec4>& GetColors(const ColorState state) const;

        /// @brief Sets the background fill type (solid, linear/radial/huestar gradient).
        void SetFillType(const FillType fillType);

        /// @brief Returns the background's fill type that shows, whether it's its own, a flavor's, or Solid
        FillType GetFillType() const;

        /// @brief Sets sections of the background to skip drawing; see Plane::SetBackgroundGaps.
        void SetGaps(const BackgroundGap& gap);

        /// @brief Returns the sections of the background skipped in drawing
        const BackgroundGap& GetGaps() const;

    private:
        /// @brief Draws the inner glow over the element as it draws now, if it is shown
        void drawInnerGlow();

        /// @brief Hands the colors of the current state to the fill.
        void setColors() override;
        
        /// @brief Draws the SVG background image over the fill, inset by the padding wherever the widget put _background.
        void drawSvg();

        /// @brief Whether the path names an SVG file, by its extension in any case.
        static bool isSvgPath(std::string_view path);

        void setCornerShape() override;
        void setShader() override;
        void setElementRasterAnimationSpeed(const f32 animationSpeed) override;
        void resetElementRasterAnimation() override;

        /// @brief Takes its values and its effects' through their layers again
        void restyle() override;
        bool resetPartSetting(const StyleSetting setting) override;

        /// @brief Shows the picture or SVG at the path, or none for an empty path
        void loadImage(std::string_view imagePath);

        /// @brief Draws the drop shadow of the element as it draws now, if the shadow is shown.
        void drawShadow();

        /// @brief Draws the glow outward from the fill's edge, at the given depth. Under the fill, drawn next, it fills under its faded edge as far as the fill hides it
        void drawGlow(const f32 depth, const bool isUnderFill);

        /// @brief Draws the linked border's inward glow under the fill or over it, whichever the border allows, when isOver says so
        void drawBorderGlow(const bool isOver);

        /// @brief Whether the linked border draws the glow, over itself
        bool isGlowDrawnByBorder() const;

        /// @brief Cuts the fill and its inner glow where the linked border lying over them has gaps, so what lies behind the
        ///        widget shows through a gap. A border with a gap between it and the fill lies around it, not over it, and cuts nothing
        void cutBorderGaps();

        /// @brief Draws the fill this far inside the size and position set, per side: top, right, bottom, left. IWidget sets it for its border gap
        void setInset(const glm::vec4& inset);

        /// @brief Sizes and places the fill inside the size and position set, less the inset
        void applyInset();

    //Geometry
        glm::vec2 _size { 0.0f }; //as set by the widget; GetSize returns it, whatever the inset
        glm::vec3 _position { 0.0f };
        glm::vec4 _inset { 0.0f };

    //Elements
        std::unique_ptr<Plane> _backgroundPlane { nullptr };
        DropShadow _dropShadow;
        std::unique_ptr<ShadowRectangle> _shadowRectangle { nullptr };
        Glow _glow;
        std::unique_ptr<GlowRectangle> _glowRectangle { nullptr };
        InnerGlow _innerGlow;
        std::unique_ptr<InnerGlowRectangle> _innerGlowRectangle { nullptr };
        static constexpr f32 _innerGlowDepthOffset { 0.0005f }; //just in front of the background, which it lies over
        Border* _linkedBorder { nullptr }; //the widget's border, linked by IWidget::useBorderGap
        std::vector<glm::vec4> _borderGapCutouts {}; //the linked border's gaps that cut the fill, packed as the border's, kept between draws
        bool _isGlowOverBorder { false };
        static constexpr f32
            _glowDepthOffset { 0.0015f }, //behind the fill, in front of the drop shadow
            _coverDepthOffset { 0.001f }; //the border's inward glow, in front of the fill or just behind it
        Texture* _backgroundImage { nullptr }; //a picture borrowed from ResourceManager, shown by _background
        std::unique_ptr<SvgTexture> _backgroundSvg { nullptr }; //an SVG background image, drawn over the fill

    //Style
        LayeredSetting<std::string> _image {}; //the image's path, which loadImage shows.
    };
}