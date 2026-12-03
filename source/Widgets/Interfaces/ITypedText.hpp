#pragma once
#include "TextTypes.hpp"
#include <memory>
#include <string_view>

namespace RetroFuturaGUI
{
    //An interface binding a typed value to a widget's displayed text
    class ITypedText
    {
    public:
        /// @brief Sets the value and renders it in the current numeric base and precision. A number is kept within SetMinValue and SetMaxValue
        template<TextValueType T>
        void SetValue(const T value, const bool emitSignal)
        {
            ensureValueStore();
            _valueStore->SetValue(value);
            clampToCaps();
            renderValueText(_valueStore->GetValueText(), emitSignal);
            reportValueFit();
        }

    //Caps and steps of a number, as a SpinBox's text box takes them
        /// @brief Sets the lowest number the value takes. SetValue and the steps stop there, and typed text below it marks the
        ///        widget invalid. Without one, only the value's type limits it. A value below it now is raised to it
        template<NumericValueType T>
        void SetMinValue(const T value, const bool emitSignal)
        {
            _minValue = std::make_unique<TextTypes>();
            _minValue->SetValue(value);
            applyCaps(emitSignal);
        }

        /// @brief Returns whether the value has a lowest number of its own (SetMinValue)
        bool HasMinValue() const;

        /// @brief Returns the lowest number the value takes, converted to T, or a value-initialized T without one (HasMinValue)
        template<NumericValueType T>
        T GetMinValue() const
        {
            if(!_minValue)
                return T {};

            return _minValue->GetValue<T>();
        }

        /// @brief Sets the highest number the value takes. SetValue and the steps stop there, and typed text above it marks the
        ///        widget invalid. Without one, only the value's type limits it. A value above it now is lowered to it
        template<NumericValueType T>
        void SetMaxValue(const T value, const bool emitSignal)
        {
            _maxValue = std::make_unique<TextTypes>();
            _maxValue->SetValue(value);
            applyCaps(emitSignal);
        }

        /// @brief Returns whether the value has a highest number of its own (SetMaxValue)
        bool HasMaxValue() const;

        /// @brief Returns the highest number the value takes, converted to T, or a value-initialized T without one (HasMaxValue)
        template<NumericValueType T>
        T GetMaxValue() const
        {
            if(!_maxValue)
                return T {};

            return _maxValue->GetValue<T>();
        }

        /// @brief Leaves the value without a lowest number of its own. Only its type limits it again
        void ClearMinValue();

        /// @brief Leaves the value without a highest number of its own. Only its type limits it again
        void ClearMaxValue();

        /// @brief Sets how far StepValue, StepUp and StepDown move the number, 1 until set. Its distance counts, not its sign
        template<NumericValueType T>
        void SetStepSize(const T value)
        {
            _stepSize = std::make_unique<TextTypes>();
            _stepSize->SetValue(value);
        }

        /// @brief Returns how far StepValue, StepUp and StepDown move the number, converted to T. 1 until set
        template<NumericValueType T>
        T GetStepSize() const
        {
            if(!_stepSize)
                return static_cast<T>(1);

            return _stepSize->GetValue<T>();
        }

        /// @brief Moves the number one step toward the highest (increase) or the lowest, within the caps. The type it moves in is
        ///        the one the value is meant to hold (Type="I32" in markup, or the last SetValue with a number), so text and
        ///        bools don't move. Typed text that doesn't read as a number moves from 0
        void StepValue(const bool increase, const bool emitSignal);

        /// @brief Moves the number one step up, as a SpinBox's button does.
        /// @note Seems obsolete next to StepValue(true, emitSignal), but the markup needs it: a function called from markup
        ///       (OnClick=@ValueBox.StepUp) can't take arguments yet, and Roux passes true for emitSignal there
        /// @bechaml slot
        void StepUp(const bool emitSignal);

        /// @brief Moves the number one step down, as a SpinBox's button does.
        /// @note Seems obsolete next to StepValue(false, emitSignal), but the markup needs it: a function called from markup
        ///       (OnClick=@ValueBox.StepDown) can't take arguments yet, and Roux passes true for emitSignal there
        /// @bechaml slot
        void StepDown(const bool emitSignal);

        /// @brief Returns the value converted to T, or a value-initialized T while there is no value store.
        template<NumericValueType T>
        T GetValue() const
        {
            if(!_valueStore)
                return T {};

            return _valueStore->GetValue<T>();
        }

        /// @brief Returns whether a value has been set or the text edited.
        bool HasValueStore() const { return _valueStore != nullptr; }

        /// @brief Returns whether the text reads as the type the value is meant to hold ("12a" doesn't as an I32), so
        ///        GetValue gives what was typed. True without a value. Caps don't count here
        bool FitsExpectedType() const;

        /// @brief Sets the numeric base used to render the value and re-renders the text.
        void SetNumericBase(const u32 base, const bool emitSignal);

        /// @brief Returns the numeric base the value renders in, 10 until set
        u32 GetNumericBase() const;

        /// @brief Sets how many decimal digits floats render with, negative for full precision, and re-renders the text.
        void SetDecimalPrecision(const i32 precision, const bool emitSignal);

        /// @brief Returns how many decimal digits floats render with, negative for full precision
        i32 GetDecimalPrecision() const;

        /// @brief Converts the stored value to another data type and re-renders the text.
        void ChangeType(const TextTypes::DataTypeID id, const bool emitSignal);

    protected:
        /// @brief Shows the given text in the widget without going back through the value store.
        virtual void renderValueText(std::string_view text, const bool emitSignal) = 0;

        /// @brief Called after every change of the value or its text with whether it reads as the type the value is meant to
        ///        hold (TextTypes::FitsExpectedType). A text box marks itself invalid while it doesn't
        virtual void valueFitChanged([[maybe_unused]] const bool fits) {}

        /// @brief Tells valueFitChanged how the value fits now, when there is a value store
        void reportValueFit();

        /// @brief Stores edited text as the value, so GetValue parses what was typed. Creates the store if needed.
        void syncValueFromText(std::string_view text);

        /// @brief Stores text that was set verbatim, but only if a store already exists.
        void updateValueStore(std::string_view text);

        void ensureValueStore();

        std::unique_ptr<TextTypes> _valueStore {};

    private:
        /// @brief Brings a number within the caps after they changed, re-rendering it only when that moved it, and tells
        ///        valueFitChanged how typed text fits them now
        void applyCaps(const bool emitSignal);

        /// @brief Moves a number outside the caps to the nearer one. Text, bools and typed text that doesn't read as the
        ///        number it's meant to be stay as they are
        /// @return Whether it moved
        bool clampToCaps();

        /// @brief Whether the value, read as the type it's meant to hold, lies within the caps. Text and bools always do
        bool isWithinCaps() const;

        /// @brief Calls function.template operator()<T>() with the C++ type the value is meant to hold, or returns otherwise
        ///        for text, bools and a widget without a value
        template<typename Result, typename Function>
        Result withNumberType(const Result otherwise, Function&& function) const;

        /// @brief The cap as T, or T's own limit without one
        template<NumericValueType T>
        static T capAs(const std::unique_ptr<TextTypes>& cap, const T limit);

        std::unique_ptr<TextTypes>
            _minValue {},
            _maxValue {},
            _stepSize {};
    };
}