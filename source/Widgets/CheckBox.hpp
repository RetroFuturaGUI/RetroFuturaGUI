#pragma once
#include "IWidget.hpp"
#include "IClickable.hpp"
#include "IncludeHelper.hpp"
#include "Parts/Background.hpp"
#include "Plane.hpp"
#include "Background.hpp"
#include "Border.hpp"
#include "SvgTexture.hpp"
#include "Icon.hpp"
#include "ResourceManager.hpp"
#include <memory>

namespace RetroFuturaGUI
{
    /// @brief A widget that visually represents a boolean. Its box is always a square (the largest one that fits into the widget's size) in the middle of it
    class CheckBox final : public IWidget, public IClickable
    {
    public:
        /// @brief Constructs a CheckBox widget under the given parent widget/window.
        CheckBox(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        CheckBox(const CheckBox&) = delete;
        CheckBox(CheckBox&&) = delete;
        ~CheckBox() = default;
        auto operator =(const CheckBox&) = delete;
        auto operator =(CheckBox&&) = delete;

        /// @brief Draws the CheckBox, including its inherited-value fill, border and checkmark
        void Draw() override;

        void SetValue(const bool value, const bool emitSignal);
        void SetInheritValueReference(bool* ref);

        /// @brief Returns the bool the CheckBox mirrors while EnableInheritedValue is on, nullptr for none
        bool* GetInheritValueReference() const;
        bool GetValue() const;

        /// @brief Checks the box if it is unchecked and the other way round, as a click on it does, while it is enabled. A
        ///        label beside it toggles it so (a LabeledCheckBox's)
        /// @note Seems obsolete next to SetValue(!GetValue(), emitSignal), but the markup needs it! A function called from
        ///       markup (OnClick=@Box.Toggle) can't take arguments yet, and Roux passes true for emitSignal there
        /// @bechaml slot
        void Toggle(const bool emitSignal);

        /// @brief Connects a slot to be called when the box was checked or unchecked, by a click or by SetValue, after the
        ///        value changed (OnClick fires before it does)
        /// @param async If true, the slot is invoked asynchronously
        void Connect_OnValueChanged(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnValueChanged slot
        void Disconnect_OnValueChanged(const typename Signal<>::Slot& slot);

        /// @brief Sets multiple inherit state fill colors (e.g. gradient stops) for the given color state.
        void SetInheritColors(std::span<const Vector4> colors, const ColorState state);

        /// @brief Returns the inherit state fill colors shown in the given color state. Selected and Invalid keep none of their own and
        ///        show the Disabled ones
        const std::vector<Vector4>& GetInheritColors(const ColorState state) const;

        /// @brief Sets the offset applied to the inherit state fill gradient's start position.
        void SetInheritGradientOffset(const f32 gradientOffset);

        /// @brief Returns the offset applied to the inherit state fill gradient's start position
        f32 GetInheritGradientOffset() const;

        /// @brief Sets the speed at which the inherit state fill gradient animates over time.
        void SetInheritGradientAnimationSpeed(const f32 animationSpeed);

        /// @brief Returns the speed at which the inherit state fill gradient animates over time
        f32 GetInheritGradientAnimationSpeed() const;

        /// @brief Sets the angle of the inherit state fill's linear gradient, in degrees.
        void SetInheritGradientDegree(const f32 degree);

        /// @brief Returns the angle of the inherit state fill's linear gradient, in degrees
        f32 GetInheritGradientDegree() const;

        /// @brief Sets the speed at which the inherit state fill gradient rotates over time.
        void SetInheritGradientRotationSpeed(const f32 rotationSpeed);

        /// @brief Returns the speed at which the inherit state fill gradient rotates over time
        f32 GetInheritGradientRotationSpeed() const;

        /// @brief Sets whether the CheckBox mirrors the bool given to SetInheritValueReference instead of keeping a value of its own.
        ///        Mirroring without a reference, it is invalid (IWidget::SetInvalid), with a red border by default
        void EnableInheritedValue(const bool enable);

        /// @brief Returns whether the CheckBox mirrors the bool given to SetInheritValueReference
        bool IsInheritedValueEnabled() const;

        /// @brief Sets the distance between the border and checkmark in pixels
        /// @param a float extressing the distance in pixels
        void SetInnerPadding(const f32 pixels);

        /// @brief Returns the distance between the border and checkmark in pixels
        f32 GetInnerPadding() const;

        /// @brief Returns the CheckBox's background
        /// @brief Returns the checkmark drawn while the box is checked
        Icon& GetCheckmark();

        /// @brief Returns the checkmark drawn while the box is checked
        const Icon& GetCheckmark() const;

        Background& GetBackground();

        /// @brief Returns the CheckBox's background
        const Background& GetBackground() const;

        /// @brief Returns the CheckBox's border
        Border& GetBorder();

        /// @brief Returns the CheckBox's border
        const Border& GetBorder() const;

    protected:
        /// @brief Sets the size of the CheckBox.
        void applySize(const Vector3& size) override;

        /// @brief Sets the world position of the CheckBox.
        void applyPosition(const Vector3& position) override;

        /// @brief The box's size's a square as wide as the widget's shorter side
        Vector2 getShapeSize() const override;

    private:
        void applyColors(const ColorState state) override;
        void setInheritFillColors();
        void interact() override;
        void updateInheritFillShape();

        std::unique_ptr<Plane> _inheritFill { nullptr };
        Icon _checkmark //its own, so its colors and place are this box's alone
        {
            ResourceManager::CreateCheckmarkIcon(&_projection),
            "CheckmarkPath",
            SvgPathFill { ._FillType = FillType::Solid, ._Colors = {}, ._GradientDegree = 35.0f, ._GradientOffset = 0.0f, ._GradientAnimationSpeed = 0.05f, ._GradientRotationSpeed = 5.0f },
            IconColors
            {
                ._Enabled = { Vector4(0.7f, 0.7f, 0.7f, 1.0f) },
                ._Disabled = { Vector4(0.3f, 0.3f, 0.3f, 1.0f) },
                ._Clicked = { Vector4(1.0f, 1.0f, 1.0f, 1.0f) },
                ._Hover = { Vector4(0.85f, 0.85f, 0.85f, 1.0f) },
                ._Selected = {}
            }
        };
        Background _background { &_projection, { ._OnCornerRadiiChange = [this]() { updateInheritFillShape(); } } }; //the inherit fill has the same corners
        Border _border { &_projection };
        bool* _inheritValue { nullptr };
        bool
            _useInheritValue { false },
            _isChecked { false };
        f32 _innerPadding { 2.0f };
        ColorState
            _inheritFillColorState { ColorState::Enabled };
        std::vector<Vector4>
            _inheritFillColorsEnabled { { 0.25f, 0.25f, 0.8f, 1.0f } },
            _inheritFillColorsDisabled { { 0.1f, 0.1f, 0.45f, 1.0f } },
            _inheritFillColorsHover { { 0.3f, 0.3f, 0.9f, 1.0f } },
            _inheritFillColorsClicked { { 0.4f, 0.4f, 1.0f, 1.0f } };
        Signal<>
            _onSetValue,
            _onSetValueAsync,
            _onValueChanged,
            _onValueChangedAsync;
    };
}