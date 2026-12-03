#include "TextTypes.hpp"

void RetroFuturaGUI::TextTypes::ChangeType(const DataTypeID id)
{
    _expectedDataType = id;

    if(_currentDataType == id)
        return;

    switch(id)
    {
        case DataTypeID::Bool:
            _value.Bool = getValueAsT<bool>(_currentDataType);
        break;
        case DataTypeID::Int8:
            _value.Int8 = getValueAsT<i8>(_currentDataType);
        break;
        case DataTypeID::Int16:
            _value.Int16 = getValueAsT<i16>(_currentDataType);
        break;
        case DataTypeID::Int32:
            _value.Int32 = getValueAsT<i32>(_currentDataType);
        break;
        case DataTypeID::Int64:
            _value.Int64 = getValueAsT<i64>(_currentDataType);
        break;
        case DataTypeID::UInt8:
            _value.UInt8 = getValueAsT<u8>(_currentDataType);
        break;
        case DataTypeID::UInt16:
            _value.UInt16 = getValueAsT<u16>(_currentDataType);
        break;
        case DataTypeID::UInt32:
            _value.UInt32 = getValueAsT<u32>(_currentDataType);
        break;
        case DataTypeID::UInt64:
            _value.UInt64 = getValueAsT<u64>(_currentDataType);
        break;
        case DataTypeID::Float32:
            _value.Float32 = getValueAsT<f32>(_currentDataType);
        break;
        case DataTypeID::Float64:
            _value.Float64 = getValueAsT<f64>(_currentDataType);
        break;
        default: //Text keeps whatever _valueText already holds
            [[unlikely]]
        break;
    }

    _currentDataType = id;
    refreshValueText();
}

const std::string& RetroFuturaGUI::TextTypes::GetValueText() const
{
    return _valueText;
}

void RetroFuturaGUI::TextTypes::SetNumericBase(const u32 base)
{
    if(1 < base && 37 > base)
        _numericBase = base;
    else
        _numericBase = 10;

    refreshValueText();
}

void RetroFuturaGUI::TextTypes::SetDecimalPrecision(const i32 precision)
{
    _precision = 32 < precision ? 32 : precision;
    refreshValueText();
}

u32 RetroFuturaGUI::TextTypes::GetNumericBase() const
{
    return _numericBase;
}

i32 RetroFuturaGUI::TextTypes::GetDecimalPrecision() const
{
    return _precision;
}

void RetroFuturaGUI::TextTypes::refreshValueText()
{
    switch(_currentDataType)
    {
        case DataTypeID::Text:
            break;
        case DataTypeID::Float32:
            _valueText = parseFloat(_value.Float32);
            break;
        case DataTypeID::Float64:
            _valueText = parseFloat(_value.Float64);
            break;
        default:
            _valueText = convertIntegralString();
            break;
    }
}

 std::string RetroFuturaGUI::TextTypes::convertIntegralString() const
{
    switch(_currentDataType)
    {
        case DataTypeID::Bool:
            return _value.Bool == true ? "true" : "false";
        case DataTypeID::Int8:
            return parseIntegral(_value.Int8);
        case DataTypeID::Int16:
            return parseIntegral(_value.Int16);
        case DataTypeID::Int32:
            return parseIntegral(_value.Int32);
        case DataTypeID::Int64:
            return parseIntegral(_value.Int64);
        case DataTypeID::UInt8:
            return parseIntegral(_value.UInt8);
        case DataTypeID::UInt16:
            return parseIntegral(_value.UInt16);
        case DataTypeID::UInt32:
            return parseIntegral(_value.UInt32);
        default: //UInt64
            return parseIntegral(_value.UInt64);
    }
}

bool RetroFuturaGUI::TextTypes::FitsExpectedType() const
{
    //Stored as a number or bool, the value is one. Only typed text can fail to read as the type
    if(DataTypeID::Text == _expectedDataType || DataTypeID::Text != _currentDataType)
        return true;

    switch(_expectedDataType)
    {
        case DataTypeID::Bool:
            return "true" == _valueText || "false" == _valueText || parseValueText<u64>().has_value(); //parseValueText<bool> reads anything else as false
        case DataTypeID::Int8:
            return parseValueText<i8>().has_value();
        case DataTypeID::Int16:
            return parseValueText<i16>().has_value();
        case DataTypeID::Int32:
            return parseValueText<i32>().has_value();
        case DataTypeID::Int64:
            return parseValueText<i64>().has_value();
        case DataTypeID::UInt8:
            return parseValueText<u8>().has_value();
        case DataTypeID::UInt16:
            return parseValueText<u16>().has_value();
        case DataTypeID::UInt32:
            return parseValueText<u32>().has_value();
        case DataTypeID::UInt64:
            return parseValueText<u64>().has_value();
        case DataTypeID::Float32:
            return parseValueText<f32>().has_value();
        case DataTypeID::Float64:
            return parseValueText<f64>().has_value();
        default:
            return true;
    }
}