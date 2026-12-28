#include "ControllerTyping.hpp"
#include "Text.hpp"
#include "Window.hpp"
#include <algorithm>
#include <array>

RetroFuturaGUI::ControllerTypingInput RetroFuturaGUI::ControllerTyping::Read()
{
    ControllerTypingAction held { ControllerTypingAction::None };
    bool isCapital { false };

    //The first controller holding something gives it
    for(const PlatformBridge::Controller& controller : PlatformBridge::Controllers::GetControllers())
    {
        if(ControllerTypingAction::None == held)
            held = readHeld(controller);

        isCapital = isCapital || PlatformBridge::Controllers::IsButtonDown(controller._Id, PlatformBridge::ControllerButton::RightShoulder);
    }

    ControllerTypingInput input { ._Action = ControllerTypingAction::None, ._IsCapital = isCapital, ._IsCapitalStart = isCapital && !_wasCapital };
    _wasCapital = isCapital;
    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };

    if(held != _heldAction)
    {
        _heldAction = held;
        _nextRepeat = now + _repeatDelay;
        input._Action = held;
    }
    else if(isRepeating(held) && now >= _nextRepeat)
    {
        _nextRepeat = now + _repeatInterval;
        input._Action = held;
    }

    return input;
}

void RetroFuturaGUI::ControllerTyping::Reset()
{
    _group = _lettersGroup;
    _letter = 0;
    _variant = 0;
}

char32_t RetroFuturaGUI::ControllerTyping::Choose(const ControllerTypingInput& input, const bool isChoosing, const Text& text)
{
    const bool
        isNextGroup { ControllerTypingAction::NextGroup == input._Action },
        changesGroup { isNextGroup || ControllerTypingAction::PreviousGroup == input._Action };
    std::vector<char32_t> letters {};

    if(changesGroup || !isChoosing)
    {
        _letter = 0;
        _variant = 0;
    }

    //On to the next group the font has something of. The last try is the group itself again
    for(uSize tried { 0 }; tried <= _scriptsGroup + _scripts.size(); ++tried)
    {
        if(changesGroup || 0 < tried)
            _group = step(_group, _scriptsGroup + _scripts.size(), isNextGroup || !changesGroup);

        letters = getLetters(_group, text);

        if(!letters.empty())
            break;
    }

    if(letters.empty())
        return 0;

    _letter = std::min(_letter, letters.size() - 1);

    if(isChoosing)
    {
        if(ControllerTypingAction::NextLetter == input._Action || ControllerTypingAction::PreviousLetter == input._Action)
        {
            _letter = step(_letter, letters.size(), ControllerTypingAction::NextLetter == input._Action);
            _variant = 0;
        }
    }

    const std::vector<char32_t> variants { getVariants(letters[_letter], text) };

    if(isChoosing && (ControllerTypingAction::NextVariant == input._Action || ControllerTypingAction::PreviousVariant == input._Action))
        _variant = step(_variant, variants.size(), ControllerTypingAction::NextVariant == input._Action);

    _variant = std::min(_variant, variants.size() - 1);
    return inCase(variants[_variant], input._IsCapital, text);
}

RetroFuturaGUI::ControllerTypingAction RetroFuturaGUI::ControllerTyping::readHeld(const PlatformBridge::Controller& controller)
{
    using enum PlatformBridge::ControllerButton;

    //By the letters printed on the buttons, Y makes a space and X deletes
    const bool
        isNintendo { PlatformBridge::ControllerKind::Nintendo == controller._Kind },
        isGameCube { PlatformBridge::ControllerKind::GameCube == controller._Kind };
    const PlatformBridge::ControllerButton
        spaceButton { isNintendo ? West : North },
        deleteButton { isNintendo ? North : isGameCube ? East : West };

    if(PlatformBridge::Controllers::IsButtonDown(controller._Id, spaceButton))
        return ControllerTypingAction::Space;

    if(PlatformBridge::Controllers::IsButtonDown(controller._Id, deleteButton))
        return ControllerTypingAction::Delete;

    if(PlatformBridge::Controllers::IsButtonDown(controller._Id, Start))
        return ControllerTypingAction::Enter;

    if(_triggerThreshold <= controller._Axes[static_cast<uSize>(PlatformBridge::ControllerAxis::RightTrigger)])
        return ControllerTypingAction::NextGroup;

    if(_triggerThreshold <= controller._Axes[static_cast<uSize>(PlatformBridge::ControllerAxis::LeftTrigger)])
        return ControllerTypingAction::PreviousGroup;

    const Vector2 stick
    {
        controller._Axes[static_cast<uSize>(PlatformBridge::ControllerAxis::RightStickX)],
        controller._Axes[static_cast<uSize>(PlatformBridge::ControllerAxis::RightStickY)]
    };

    switch(Window::snapStick(stick))
    {
        case SelectionDirection::Up:
            return ControllerTypingAction::NextLetter;
        case SelectionDirection::Down:
            return ControllerTypingAction::PreviousLetter;
        case SelectionDirection::Right:
            return ControllerTypingAction::NextVariant;
        case SelectionDirection::Left:
            return ControllerTypingAction::PreviousVariant;
        default:
            return ControllerTypingAction::None;
    }
}

bool RetroFuturaGUI::ControllerTyping::isRepeating(const ControllerTypingAction action)
{
    switch(action)
    {
        case ControllerTypingAction::NextLetter:
        case ControllerTypingAction::PreviousLetter:
        case ControllerTypingAction::NextVariant:
        case ControllerTypingAction::PreviousVariant:
        case ControllerTypingAction::Space:
        case ControllerTypingAction::Delete:
            return true;
        default:
            return false;
    }
}

std::vector<char32_t> RetroFuturaGUI::ControllerTyping::getLetters(const uSize group, const Text& text)
{
    //The ones used most come first
    static constexpr std::u32string_view signs { U".,!?'\"-:;()/@&+*=#%_~<>[]{}|\\^`€£¥$¢§°©®™«»„“”‘’–—…¿¡·×÷±²³µ¶。、「」『』・〜！？" };
    std::vector<char32_t> letters {};

    if(_signsGroup == group)
    {
        std::ranges::copy_if(signs, std::back_inserter(letters), [&text](const char32_t sign) { return text.HasCharacter(sign); });
        return letters;
    }

    const std::pair<char32_t, char32_t> range
    {
        _lettersGroup == group ? std::pair { U'a', U'z' }
            : _digitsGroup == group ? std::pair { U'0', U'9' }
            : _scripts[group - _scriptsGroup]
    };
    std::vector<char32_t> capitals {};

    for(char32_t character { range.first }; character <= range.second; ++character)
    {
        const char32_t capital { toCapital(character) };

        if(capital != character)
            capitals.push_back(capital);
    }

    for(char32_t character { range.first }; character <= range.second; ++character)
    {
        if(isVariant(character) || std::ranges::contains(capitals, character) || !text.HasCharacter(character))
            continue;

        letters.push_back(character);
    }

    return letters;
}

std::vector<char32_t> RetroFuturaGUI::ControllerTyping::getVariants(const char32_t letter, const Text& text)
{
    std::vector<char32_t> variants { letter };

    //Katakana has the same variants as hiragana
    const bool isKatakana { 0x30A1 <= letter && 0x30F6 >= letter };
    const char32_t offset { isKatakana ? static_cast<char32_t>(_katakanaOffset) : 0 };

    for(const char32_t listed : findVariants(letter - offset))
    {
        const char32_t variant { listed + offset };

        if(letter != variant && text.HasCharacter(variant))
            variants.push_back(variant);
    }

    return variants;
}

std::span<const std::u32string_view> RetroFuturaGUI::ControllerTyping::getVariantLists()
{
    //Each list starts with the letter itself. The ones used most follow it
    static constexpr std::array lists
    {
        std::u32string_view { U"aäáàâãåæāăą" }, std::u32string_view { U"cçćčĉċ" }, std::u32string_view { U"dďđð" },
        std::u32string_view { U"eéèêëēėęěĕ" }, std::u32string_view { U"gğģĝġ" }, std::u32string_view { U"hĥħ" },
        std::u32string_view { U"iíìîïīįıĩĭ" }, std::u32string_view { U"jĵ" }, std::u32string_view { U"kķ" },
        std::u32string_view { U"lłĺļľŀ" }, std::u32string_view { U"nñńņňŋ" }, std::u32string_view { U"oöóòôõøœōőŏ" },
        std::u32string_view { U"rŕřŗ" }, std::u32string_view { U"sßśşšșŝ" }, std::u32string_view { U"tţťțþŧ" },
        std::u32string_view { U"uüúùûūůűųŭũ" }, std::u32string_view { U"wŵ" }, std::u32string_view { U"yýÿŷ" },
        std::u32string_view { U"zźżž" },
        std::u32string_view { U"αά" }, std::u32string_view { U"εέ" }, std::u32string_view { U"ηή" },
        std::u32string_view { U"ιίϊΐ" }, std::u32string_view { U"οό" }, std::u32string_view { U"σς" },
        std::u32string_view { U"υύϋΰ" }, std::u32string_view { U"ωώ" },
        std::u32string_view { U"гґѓ" }, std::u32string_view { U"дђ" }, std::u32string_view { U"еёєѐ" },
        std::u32string_view { U"иіїѝ" }, std::u32string_view { U"кќ" }, std::u32string_view { U"уў" },
        std::u32string_view { U"اأإآٱ" }, std::u32string_view { U"وؤ" }, std::u32string_view { U"هة" }, std::u32string_view { U"يىئ" },
        std::u32string_view { U"あぁ" }, std::u32string_view { U"いぃ" }, std::u32string_view { U"うぅゔ" },
        std::u32string_view { U"えぇ" }, std::u32string_view { U"おぉ" }, std::u32string_view { U"かがゕ" },
        std::u32string_view { U"きぎ" }, std::u32string_view { U"くぐ" }, std::u32string_view { U"けげゖ" },
        std::u32string_view { U"こご" }, std::u32string_view { U"さざ" }, std::u32string_view { U"しじ" },
        std::u32string_view { U"すず" }, std::u32string_view { U"せぜ" }, std::u32string_view { U"そぞ" },
        std::u32string_view { U"ただ" }, std::u32string_view { U"ちぢ" }, std::u32string_view { U"つっづ" },
        std::u32string_view { U"てで" }, std::u32string_view { U"とど" }, std::u32string_view { U"はばぱ" },
        std::u32string_view { U"ひびぴ" }, std::u32string_view { U"ふぶぷ" }, std::u32string_view { U"へべぺ" },
        std::u32string_view { U"ほぼぽ" }, std::u32string_view { U"やゃ" }, std::u32string_view { U"ゆゅ" },
        std::u32string_view { U"よょ" }, std::u32string_view { U"わゎ" }
    };

    return lists;
}

std::u32string_view RetroFuturaGUI::ControllerTyping::findVariants(const char32_t letter)
{
    for(const std::u32string_view variants : getVariantLists())
    {
        if(letter == variants.front())
            return variants;
    }

    return {};
}

bool RetroFuturaGUI::ControllerTyping::isVariant(const char32_t character)
{
    const char32_t listed { 0x30A1 <= character && 0x30F6 >= character ? static_cast<char32_t>(character - _katakanaOffset) : character };
    return std::ranges::any_of(getVariantLists(), [listed](const std::u32string_view variants) { return variants.substr(1).contains(listed); });
}

char32_t RetroFuturaGUI::ControllerTyping::toCapital(const char32_t character)
{
    const auto isWithin { [character](const char32_t first, const char32_t last) { return first <= character && last >= character; } };

    switch(character)
    {
        case U'ß':
            return U'ẞ';
        case U'ÿ':
            return U'Ÿ';
        case U'ı':
            return U'I';
        case U'ς':
            return U'Σ';
        case U'ά':
            return U'Ά';
        case U'ό':
            return U'Ό';
        case U'÷': //lies among the letters
        case U'ĸ': //the ones without a capital
        case U'ŉ':
        case U'ΰ':
        case U'ΐ':
            return character;
        default:
        break;
    }

    if(isWithin(U'a', U'z') || isWithin(U'à', U'þ') || isWithin(U'α', U'ϋ') || isWithin(U'а', U'я'))
        return character - 0x20;

    if(isWithin(U'έ', U'ί'))
        return character - 0x25;

    if(isWithin(U'ύ', U'ώ'))
        return character - 0x3F;

    if(isWithin(U'ѐ', U'џ'))
        return character - 0x50;

    //Pairs, the capital right before its letter. On odd code points here, and on even ones there
    const bool isOdd { 1 == character % 2 };

    if(isOdd && (isWithin(0x0100, 0x0137) || isWithin(0x014A, 0x0177) || isWithin(0x0218, 0x021B) || isWithin(0x0490, 0x0491)))
        return character - 1;

    if(!isOdd && (isWithin(0x0139, 0x0148) || isWithin(0x0179, 0x017E)))
        return character - 1;

    return character;
}

char32_t RetroFuturaGUI::ControllerTyping::inCase(const char32_t character, const bool isCapital, const Text& text)
{
    if(!isCapital)
        return character;

    const char32_t capital { toCapital(character) };
    return text.HasCharacter(capital) ? capital : character;
}

uSize RetroFuturaGUI::ControllerTyping::step(const uSize index, const uSize count, const bool isForward)
{
    return isForward ? (index + 1) % count : (index + count - 1) % count;
}