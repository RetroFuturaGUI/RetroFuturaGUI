#pragma once
#include "IncludeHelper.hpp"
#include "Selection.hpp"
#include "PlatformBridge.hpp"
#include <array>
#include <chrono>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace RetroFuturaGUI
{
    class Text;

    /// @brief What a controller asks of the text being edited
    enum class ControllerTypingAction : u32
    {
        None,
        NextLetter,
        PreviousLetter,
        NextVariant, //ä, á, à, ...
        PreviousVariant,
        NextGroup, //letters, digits, signs, the font's other scripts
        PreviousGroup,
        Space,
        Delete,
        Enter
    };

    /// @brief This frame's typing with the controllers
    struct ControllerTypingInput
    {
        ControllerTypingAction _Action { ControllerTypingAction::None };
        bool
            _IsCapital { false }, //the right shoulder button (Z) is held
            _IsCapitalStart { false }; //it went down this frame
    };

    /// @brief Typing without a keyboard. The right stick scrolls through the characters the text's font has, the triggers switch
    ///        between groups of them, and buttons make a space, delete and break the line. TextEditor puts the characters in
    class ControllerTyping final
    {
    public:
        /// @brief Reads what the controllers ask for in this frame. A held stick or button repeats but the triggers and Start don't
        ControllerTypingInput Read();

        /// @brief Starts over with the letters as each edit does
        void Reset();

        /// @brief Returns the character the input leads to
        /// @param isChoosing Whether a character is being chosen, which the input changes. Otherwise it is the group's first
        /// @return 0 when the text's font has none
        char32_t Choose(const ControllerTypingInput& input, const bool isChoosing, const Text& text);

    private:
        /// @brief What a controller holds down now
        static ControllerTypingAction readHeld(const PlatformBridge::Controller& controller);

        static bool isRepeating(const ControllerTypingAction action);

        /// @brief The group's characters which the text's font has, each without its variants
        static std::vector<char32_t> getLetters(const uSize group, const Text& text);

        /// @brief The letter and its variants which the text's font has
        static std::vector<char32_t> getVariants(const char32_t letter, const Text& text);

        /// @brief The letters that have variants, each in a list with them
        static std::span<const std::u32string_view> getVariantLists();

        /// @brief The list a letter's variants are in, the letter first. Empty for a letter without any
        static std::u32string_view findVariants(const char32_t letter);

        /// @brief Whether the character is another one's variant and isn't listed on its own
        static bool isVariant(const char32_t character);

        /// @brief The letter's capital or the character itself when it has none
        static char32_t toCapital(const char32_t character);

        /// @brief The capital when asked for and the text's font has it. Else the character itself
        static char32_t inCase(const char32_t character, const bool isCapital, const Text& text);

        /// @brief Moves an index one step on or back from one end around to the other
        static uSize step(const uSize index, const uSize count, const bool isForward);

        static constexpr uSize
            _lettersGroup { 0 },
            _digitsGroup { 1 },
            _signsGroup { 2 },
            _scriptsGroup { 3 }, //the first of the scripts
            _katakanaOffset { 0x60 }; //from a Hiragana character to the same one in Katakana
        static constexpr std::array<std::pair<char32_t, char32_t>, 7> _scripts //a group each from the first character to the last
        {{
            { 0x0388, 0x03CE }, //Greek
            { 0x0400, 0x045F }, //Cyrillic
            { 0x05D0, 0x05EA }, //Hebrew
            { 0x0621, 0x0652 }, //Arabic
            { 0x0E01, 0x0E5B }, //Thai
            { 0x3041, 0x3096 }, //Hiragana
            { 0x30A1, 0x30FC } //Katakana
        }};
        static constexpr f32 _triggerThreshold { 0.5f };
        static constexpr std::chrono::milliseconds
            _repeatDelay { 400 },
            _repeatInterval { 110 };

        uSize
            _group { _lettersGroup },
            _letter { 0 }, //within the group
            _variant { 0 }; //of the letter
        ControllerTypingAction _heldAction { ControllerTypingAction::None };
        std::chrono::steady_clock::time_point _nextRepeat {};
        bool _wasCapital { false };
    };
}