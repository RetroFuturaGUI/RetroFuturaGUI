#pragma once
#include "IWidget.hpp"
#include "IClickable.hpp"
#include "IncludeHelper.hpp"
#include "Plane.hpp"
#include "Background.hpp"
#include "Border.hpp"
#include "Label.hpp"
#include <memory>

namespace RetroFuturaGUI
{
    class RadioButtonGroup;

    /// @brief A radiobutton
    class RadioButton final : public IWidget, public IClickable
    {
    public:
        /// @brief Constructs a RadioButton widget under the given parent widget/window.
        RadioButton(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow, RadioButtonGroup* parentGroup);
        RadioButton(const RadioButton&) = delete;
        RadioButton(RadioButton&&) = delete;
        ~RadioButton() = default;
        auto operator =(const RadioButton&) = delete;
        auto operator =(RadioButton&&) = delete;

        /// @brief Draws the button, including its Inherit, border and label text.
        void Draw() override;

        /// @brief Sets the RadioButton's value
        /// @param value (const bool): the value set the RadioButton should represent
        /// @param emitSignal (const bool): whether the onSetValue signal should be emitted
        void SetValue(const bool value, const bool emitSignal);

        /// @brief Sets the parent RadioButtonGroup
        /// @param parentGroup (RadioButtonGroup*): A pointer to the parent RadioButtonGroup
        void SetParentGroup(RadioButtonGroup* parentGroup);

        /// @brief Returns the parent RadioButtonGroup, nullptr for none
        RadioButtonGroup* GetParentGroup() const;

        /// @brief Returns the current value
        /// @return a boolean value representing the RadioButton's current state
        bool GetValue() const;
        
        /// @brief Sets multiple Indicator state fill colors (e.g. gradient stops) for the given color state.
        void SetIndicatorColors(std::span<const Vector4> colors, const ColorState state);

        /// @brief Returns the Indicator state fill colors shown in the given color state. Selected and Invalid keep none of their own and
        ///        show the Disabled ones
        const std::vector<Vector4>& GetIndicatorColors(const ColorState state) const;

        /// @brief Sets the offset applied to the Indicator state fill gradient's start position.
        void SetIndicatorGradientOffset(const f32 gradientOffset);

        /// @brief Returns the offset applied to the Indicator state fill gradient's start position
        f32 GetIndicatorGradientOffset() const;

        /// @brief Sets the speed at which the Indicator state fill gradient animates over time.
        void SetIndicatorGradientAnimationSpeed(const f32 animationSpeed);

        /// @brief Returns the speed at which the Indicator state fill gradient animates over time
        f32 GetIndicatorGradientAnimationSpeed() const;

        /// @brief Sets the angle of the Indicator state fill's linear gradient, in degrees.
        void SetIndicatorGradientDegree(const f32 degree);

        /// @brief Returns the angle of the Indicator state fill's linear gradient, in degrees
        f32 GetIndicatorGradientDegree() const;

        /// @brief Sets the speed at which the Indicator state fill gradient rotates over time.
        void SetIndicatorGradientRotationSpeed(const f32 rotationSpeed);

        /// @brief Returns the speed at which the Indicator state fill gradient rotates over time
        f32 GetIndicatorGradientRotationSpeed() const;

        /// @brief Sets the distance between border and Indicator in pixels
        /// @param a float extressing the distance in pixels
        void SetIndicatorPadding(const f32 pixels);

        /// @brief Returns the distance between border and Indicator in pixels
        f32 GetIndicatorPadding() const;
        
        /// @brief Returns the radio button's background
        Background& GetBackground();
        
        /// @brief Returns the radio button's background
        const Background& GetBackground() const;
        
        /// @brief Returns the radio button's border
        Border& GetBorder();
        
        /// @brief Returns the radio button's border
        const Border& GetBorder() const;

        /// @brief Returns the label beside the button. Its text, size and look. Its group lays the two out side by side, and
        ///        again whenever the label's text or the button's size changes
        Label& GetLabel();
        const Label& GetLabel() const;

    protected:
        /// @brief Sets the size of the button.
        void applySize(const Vector3& size) override;

        /// @brief Sets the world position of the button.
        void applyPosition(const Vector3& position) override;

        /// @brief As wide as high (the button is stretched)
        Vector2 getShapeSize() const override;

    private:
        void applyColors(const ColorState state) override;
        void setIndicatorColors();
        void interact() override;
        void updateIndicatorShape();

        std::unique_ptr<Plane> _indicator { nullptr };
        Background _background { &_projection, { ._OnCornerRadiiChange = [this]() { updateIndicatorShape(); } } }; //the indicator's corners follow the background's
        Border _border { &_projection, { ._OnWidthChange = [this]() { updateIndicatorShape(); }, ._OnCornerRadiiChange = {} } }; //and sit inside the border
        Label _label; //named after the button, with "Label" appended
        RadioButtonGroup* _parentGroup { nullptr };
        bool _isChecked { false };
        f32 _indicatorPadding { 2.0f };
        ColorState _indicatorColorState { ColorState::Enabled };
        std::vector<Vector4>
            _indicatorColorsEnabled { { 0.25f, 0.25f, 0.8f, 1.0f } },
            _indicatorColorsDisabled { { 0.1f, 0.1f, 0.45f, 1.0f } },
            _indicatorColorsHover { { 0.3f, 0.3f, 0.9f, 1.0f } },
            _indicatorColorsClicked { { 0.4f, 0.4f, 1.0f, 1.0f } };
            
        Signal<>
            _onSetValue,
            _onSetValueAsync,
            _onValueChanged,
            _onValueChangedAsync;
    };
}