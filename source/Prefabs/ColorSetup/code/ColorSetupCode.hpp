#pragma once
#include "ColorSetupCode_p.hpp"
#include <optional>
#include <string>
#include <string_view>

namespace RetroFuturaGUI::Prefabs
{
    /// @brief The ColorSetup prefab's code: keeps the picker, the preview, the sliders, the hex box and the component boxes
    ///        showing the same color, whichever of them the user changed. Every widget is set without its signal, so
    ///        showing a color never comes back here.
    class ColorSetupCode final : public ColorSetupCode_p
    {
    public:
        explicit ColorSetupCode(const ColorSetup& widgets) : ColorSetupCode_p(widgets) {}

    privateSlots:
        void Initialize() override;
        void FromPicker() override;
        void FromSliders() override;
        void FromHex() override;
        void FromComponents() override;
        void AlphaChanged() override;
        void ModeChanged() override;

    private:
        /// @brief How the component boxes show the color, in the mode box's order.
        enum class Mode : u32
        {
            RGB, // 0 to 255
            HSV, // hue in degrees, saturation, value and alpha in percent
            RGBF // 0 to 1
        };

        /// @brief Which widget a color came from: that one already shows it, and is left alone.
        enum class ColorSource : u32
        {
            Picker,
            Sliders,
            Text
        };

        /// @brief Takes the color as the one shown, keeping the hue and saturation it can't tell (a grey, black), and shows
        ///        it everywhere but where it came from.
        void takeColor(const glm::vec4& color, const ColorSource source);

        /// @brief Shows the color held now everywhere but in the widget it came from.
        void showColor(const ColorSource source);

        /// @brief Shows the color in the hex box and the component boxes, as the mode and the alpha flag say.
        void showText();

        /// @brief Gives the component boxes and their labels the mode's names, types and caps.
        void applyMode();

        /// @brief Shows or hides the alpha slider and the fourth component, and turns the picker's alpha on or off.
        void applyAlpha();

        /// @brief The color the component boxes hold, read as the mode says, or nothing while one doesn't read as a number.
        std::optional<glm::vec4> readComponents() const;

        /// @brief Hue in degrees (0 to 360), saturation and value (0 to 1) of an RGB color. The hue of a grey and the
        ///        saturation of black are the fallback's.
        static glm::vec3 toHsv(const glm::vec3& rgb, const glm::vec3& fallback);

        /// @brief The RGB color of a hue in degrees, a saturation and a value.
        static glm::vec3 toRgb(const glm::vec3& hsv);

        /// @brief #RRGGBB, or #RRGGBBAA with alpha.
        static std::string toHex(const glm::vec4& color, const bool withAlpha);

        /// @brief The color of #RRGGBB or #RRGGBBAA (the # may be left out), or nothing for other text.
        static std::optional<glm::vec4> fromHex(std::string_view text);

        /// @brief A channel from 0 to 1 as a whole number from 0 to the scale.
        static i32 toWhole(const f32 channel, const f32 scale);

        glm::vec4 _color { 1.0f }; //the color shown, alpha 1 while alpha is off.
        glm::vec3 _hsv { 0.0f, 0.0f, 1.0f }; //its hue, saturation and value, kept where the color can't tell them.
        f32 _alpha { 1.0f }; //the alpha to come back to when alpha is turned on again.
        bool _isAlphaEnabled { true };
        Mode _mode { Mode::RGB };
    };
}
