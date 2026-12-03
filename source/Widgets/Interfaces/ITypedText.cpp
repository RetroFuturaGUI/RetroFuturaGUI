#include "ITypedText.hpp"
#include <limits>
#include <type_traits>

void RetroFuturaGUI::ITypedText::SetNumericBase(const u32 base, const bool emitSignal)
{
    ensureValueStore();
    _valueStore->SetNumericBase(base);

    if(_valueStore->GetDataType() != TextTypes::DataTypeID::Text) //text reads the same in every base
        renderValueText(_valueStore->GetValueText(), emitSignal);

    reportValueFit(); //typed text that read as a number in one base may not in another
}

u32 RetroFuturaGUI::ITypedText::GetNumericBase() const
{
    if(!_valueStore)
        return TextTypes::DefaultNumericBase;

    return _valueStore->GetNumericBase();
}

void RetroFuturaGUI::ITypedText::SetDecimalPrecision(const i32 precision, const bool emitSignal)
{
    ensureValueStore();
    _valueStore->SetDecimalPrecision(precision);

    const TextTypes::DataTypeID dataType { _valueStore->GetDataType() };

    if(dataType == TextTypes::DataTypeID::Float32 || dataType == TextTypes::DataTypeID::Float64) //only floats have decimals
        renderValueText(_valueStore->GetValueText(), emitSignal);
}

i32 RetroFuturaGUI::ITypedText::GetDecimalPrecision() const
{
    if(!_valueStore)
        return TextTypes::DefaultDecimalPrecision;

    return _valueStore->GetDecimalPrecision();
}

void RetroFuturaGUI::ITypedText::ChangeType(const TextTypes::DataTypeID id, const bool emitSignal)
{
    ensureValueStore();
    _valueStore->ChangeType(id);
    renderValueText(_valueStore->GetValueText(), emitSignal);
    reportValueFit();
}

void RetroFuturaGUI::ITypedText::syncValueFromText(std::string_view text)
{
    ensureValueStore();
    _valueStore->SetValue(text);
    reportValueFit();
}

void RetroFuturaGUI::ITypedText::updateValueStore(std::string_view text)
{
    if(!_valueStore)
        return;

    _valueStore->SetValue(text);
    reportValueFit();
}

void RetroFuturaGUI::ITypedText::reportValueFit()
{
    if(!_valueStore)
        return;

    valueFitChanged(_valueStore->FitsExpectedType() && isWithinCaps());
}

template<typename Result, typename Function>
Result RetroFuturaGUI::ITypedText::withNumberType(const Result otherwise, Function&& function) const
{
    if(!_valueStore)
        return otherwise;

    switch(_valueStore->GetExpectedType())
    {
        case TextTypes::DataTypeID::Int8:
            return function.template operator()<i8>();
        case TextTypes::DataTypeID::Int16:
            return function.template operator()<i16>();
        case TextTypes::DataTypeID::Int32:
            return function.template operator()<i32>();
        case TextTypes::DataTypeID::Int64:
            return function.template operator()<i64>();
        case TextTypes::DataTypeID::UInt8:
            return function.template operator()<u8>();
        case TextTypes::DataTypeID::UInt16:
            return function.template operator()<u16>();
        case TextTypes::DataTypeID::UInt32:
            return function.template operator()<u32>();
        case TextTypes::DataTypeID::UInt64:
            return function.template operator()<u64>();
        case TextTypes::DataTypeID::Float32:
            return function.template operator()<f32>();
        case TextTypes::DataTypeID::Float64:
            return function.template operator()<f64>();
        default: //Text and Bool have no steps or caps
            return otherwise;
    }
}

template<RetroFuturaGUI::NumericValueType T>
T RetroFuturaGUI::ITypedText::capAs(const std::unique_ptr<TextTypes>& cap, const T limit)
{
    if(!cap)
        return limit;

    return cap->GetValue<T>();
}

bool RetroFuturaGUI::ITypedText::isWithinCaps() const
{
    return withNumberType(true, [this]<NumericValueType T>()
    {
        const T value { _valueStore->GetValue<T>() };
        return capAs<T>(_minValue, std::numeric_limits<T>::lowest()) <= value && capAs<T>(_maxValue, std::numeric_limits<T>::max()) >= value;
    });
}

bool RetroFuturaGUI::ITypedText::clampToCaps()
{
    if(!_valueStore || !_valueStore->FitsExpectedType())
        return false;

    return withNumberType(false, [this]<NumericValueType T>()
    {
        const T
            value { _valueStore->GetValue<T>() },
            minValue { capAs<T>(_minValue, std::numeric_limits<T>::lowest()) },
            maxValue { capAs<T>(_maxValue, std::numeric_limits<T>::max()) },
            clamped { value < minValue ? minValue : maxValue < value ? maxValue : value };

        if(clamped == value)
            return false;

        _valueStore->SetValue(clamped);
        return true;
    });
}

void RetroFuturaGUI::ITypedText::applyCaps(const bool emitSignal)
{
    if(!_valueStore)
        return;

    if(clampToCaps())
        renderValueText(_valueStore->GetValueText(), emitSignal);

    reportValueFit();
}

void RetroFuturaGUI::ITypedText::ClearMinValue()
{
    _minValue.reset();
    reportValueFit();
}

void RetroFuturaGUI::ITypedText::ClearMaxValue()
{
    _maxValue.reset();
    reportValueFit();
}

bool RetroFuturaGUI::ITypedText::HasMinValue() const
{
    return _minValue != nullptr;
}

bool RetroFuturaGUI::ITypedText::HasMaxValue() const
{
    return _maxValue != nullptr;
}

void RetroFuturaGUI::ITypedText::StepValue(const bool increase, const bool emitSignal)
{
    withNumberType(false, [this, increase, emitSignal]<NumericValueType T>()
    {
        const T
            minValue { capAs<T>(_minValue, std::numeric_limits<T>::lowest()) },
            maxValue { capAs<T>(_maxValue, std::numeric_limits<T>::max()) },
            read { _valueStore->GetValue<T>() },
            value { read < minValue ? minValue : maxValue < read ? maxValue : read }, //from the nearer cap when outside them.
            size { capAs<T>(_stepSize, T { 1 }) },
            step { [size]() { if constexpr (std::is_signed_v<T>) return T { 0 } > size ? static_cast<T>(-size) : size; else return size; }() };

        SetValue<T>(StepToward(value, step, increase ? maxValue : minValue), emitSignal);
        return true;
    });
}

void RetroFuturaGUI::ITypedText::StepUp(const bool emitSignal)
{
    StepValue(true, emitSignal);
}

void RetroFuturaGUI::ITypedText::StepDown(const bool emitSignal)
{
    StepValue(false, emitSignal);
}

void RetroFuturaGUI::ITypedText::ensureValueStore()
{
    if(!_valueStore)
        _valueStore = std::make_unique<TextTypes>();
}
bool RetroFuturaGUI::ITypedText::FitsExpectedType() const
{
    if(!_valueStore)
        return true;

    return _valueStore->FitsExpectedType();
}