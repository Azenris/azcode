
#include <iostream>
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <climits>
#include <cstdlib>

#include "value.h"
#include "interpreter.h"

[[noreturn]] static void value_fatal( RESULT_CODE resultCode, const char *message )
{
	con::println( stderr, "[Value] {}", message );
	exit( resultCode );
}

[[noreturn]] static void value_fatal( RESULT_CODE resultCode, const std::string message )
{
	con::println( stderr, "[Value] {}", message );
	exit( resultCode );
}

template <typename... T>
[[noreturn]] static void value_fatal( RESULT_CODE resultCode, std::format_string<T...> fmt, T&&... args )
{
	con::println( stderr, "[Value] {}", std::format( fmt, std::forward<T>( args )...) );
	exit( resultCode );
}

[[noreturn]] static void value_fatal( RESULT_CODE resultCode, struct Interpreter *interpreter, Node *node, const char *message )
{
	con::println( stderr, "[Value] {} {}", message, interpreter->fail_at( node ) );
	exit( resultCode );
}

[[noreturn]] static void value_fatal( RESULT_CODE resultCode, struct Interpreter *interpreter, Node *node, const std::string message )
{
	con::println( stderr, "[Value] {} {}", message, interpreter->fail_at( node ) );
	exit( resultCode );
}

template <typename... T>
[[noreturn]] static void value_fatal( RESULT_CODE resultCode, struct Interpreter *interpreter, Node *node, std::format_string<T...> fmt, T&&... args )
{
	con::println( stderr, "[Value] {} {}", std::format( fmt, std::forward<T>( args )...), interpreter->fail_at( node ) );
	exit( resultCode );
}

[[nodiscard]] static i64 stoll_i64( const std::string &str )
{
	i64 value;
	if ( parse_integer_literal( &value, str.c_str() ) != ToIntResult::Success )
		value_fatal( RESULT_CODE_CANNOT_CONVERT_TO_INT, "Could not convert value to i64 ( {} ).", str );
	return value;
}

Value::Value( ValueType type )
	: type( type )
	, scope( SCOPE_NONE )
{
	switch ( type )
	{
	case ValueType::Struct:
		map[ "parent" ] = nullptr;
		map[ "count" ] = Value( BuiltinFunctionID::ArrCount );
		break;

	case ValueType::Arr:
		map[ "push" ] = Value( BuiltinFunctionID::ArrPush );
		map[ "pop" ] = Value( BuiltinFunctionID::ArrPop );
		map[ "count" ] = Value( BuiltinFunctionID::ArrCount );
		map[ "sort" ] = Value( BuiltinFunctionID::ArrSort );
		map[ "tally" ] = Value( BuiltinFunctionID::ArrTally );
		break;

	default:
		break;
	}
}

Value & Value::operator = ( const Value &rhs )
{
	Value &l = deref();
	const Value &r = rhs.deref();

	l.type = r.type;

	switch ( l.type )
	{
	case ValueType::TokenID: l.tokenID = r.tokenID; break;
	case ValueType::KeywordID: l.keywordID = r.keywordID; break;
	case ValueType::NumberI32: l.valueI32 = r.valueI32; break;
	case ValueType::NumberI64: l.valueI64 = r.valueI64; break;
	case ValueType::Node: l.valueNode = r.valueNode; break;
	case ValueType::InbuiltFunc: l.valueInbuiltFunc = r.valueInbuiltFunc; break;
	case ValueType::Reference: l.valueRef = r.valueRef; break;
	case ValueType::File: break;
	case ValueType::Command: l.keywordID = r.keywordID; break;
	default: break;
	}

	l.file = r.file;
	l.valueString = r.valueString;
	l.arr = r.arr;
	l.map = r.map;
	l.returnUse = r.returnUse;

	for ( auto &entry : l.map )
		entry.second.update_parent( &l );

	return *this;
}

Value Value::operator [] ( i64 index )
{
	if ( type == ValueType::Reference )
		return (*this->valueRef)[ index ];

	if ( type != ValueType::Arr )
		value_fatal( RESULT_CODE_VALUE_SUBSCRIPT_OF_NON_ARRAY, "Attempting to access subscript of value that isn't an array. ( {} ).", *this );

	if ( index < 0 || index >= static_cast<i64>( arr.size() ) )
		value_fatal( RESULT_CODE_VALUE_SUBSCRIPT_OUT_OF_RANGE, "Attempting to access subscript of value out of bounds[ {} ]. ( {} ).", index, *this );

	return &arr[ index ];
}

void Value::update_parent( Value *parent )
{
	if ( type != ValueType::Struct )
		return;

	Value &value = map[ "parent" ];
	value.type = ValueType::Reference;
	value.scope = SCOPE_NONE;
	value.valueRef = parent;

	for ( auto &entry : map )
		entry.second.update_parent( this );
}

bool Value::get_as_bool( Interpreter *interpreter, Node *node )
{
	switch ( type )
	{
	case ValueType::Undefined: return false;
	case ValueType::NumberI32: return valueI32 != 0;
	case ValueType::NumberI64: return valueI64 != 0;
	case ValueType::StringLiteral: return !valueString.empty();
	case ValueType::Struct: return !map.empty();
	case ValueType::Arr: return !arr.empty();
	case ValueType::TokenID: return false;
	case ValueType::KeywordID: return false;
	case ValueType::Node: return valueNode;
	case ValueType::InbuiltFunc: return false;
	case ValueType::Reference: return valueRef->get_as_bool( interpreter, node );
	case ValueType::File: return file && file->is_open();
	case ValueType::Command: return false;
	default: break;
	}

	value_fatal( RESULT_CODE_VALUE_CANNOT_CONVERT, interpreter, node, "Cannot convert from {} to bool.", *this );
}

i32 Value::get_as_i32( Interpreter *interpreter, Node *node )
{
	switch ( type )
	{
	case ValueType::Undefined: return 0;
	case ValueType::NumberI32: return valueI32;
	case ValueType::NumberI64: return static_cast<i32>( valueI64 );

	case ValueType::StringLiteral:
		{
			if ( valueString.empty() )
				return 0;
			i32 idx;
			if ( parse_integer_literal( &idx, valueString.c_str() ) == ToIntResult::Success )
				return idx;
		}
		break;

	case ValueType::Reference:
		return valueRef->get_as_i32( interpreter, node );

	case ValueType::File:
		return file && file->is_open();

	default:
		break;
	}

	value_fatal( RESULT_CODE_VALUE_CANNOT_CONVERT, interpreter, node, "Cannot convert from {} to i32.", *this );
}

i64 Value::get_as_i64( Interpreter *interpreter, Node *node )
{
	switch ( type )
	{
	case ValueType::Undefined: return 0;
	case ValueType::NumberI32: return valueI32;
	case ValueType::NumberI64: return valueI64;

	case ValueType::StringLiteral:
		{
			if ( valueString.empty() )
				return 0;
			i64 idx;
			if ( parse_integer_literal( &idx, valueString.c_str() ) == ToIntResult::Success )
				return idx;
		}
		break;

	case ValueType::Reference:
		return valueRef->get_as_i64( interpreter, node );

	case ValueType::File:
		return file && file->is_open();

	default:
		break;
	}

	value_fatal( RESULT_CODE_VALUE_CANNOT_CONVERT, interpreter, node, "Cannot convert from {} to i64.", *this );
}

std::string Value::get_as_string( Interpreter *interpreter, Node *node )
{
	switch ( type )
	{
	case ValueType::Undefined: return "Undefined";
	case ValueType::NumberI32: return std::to_string( valueI32 );
	case ValueType::NumberI64: return std::to_string( valueI64 );
	case ValueType::StringLiteral: return valueString;
	case ValueType::Reference: return valueRef->get_as_string( interpreter, node );
	case ValueType::File: return valueString;
	default: break;
	}

	value_fatal( RESULT_CODE_VALUE_CANNOT_CONVERT, interpreter, node, "Cannot convert from {} to string.", *this );
}

i64 Value::count() const
{
	switch ( type )
	{
	case ValueType::Undefined: return 0;
	case ValueType::NumberI32: return 0;
	case ValueType::NumberI64: return 0;
	case ValueType::StringLiteral: return valueString.size();
	case ValueType::Struct: return map.size();
	case ValueType::Arr: return arr.size();
	case ValueType::TokenID: return 0;
	case ValueType::KeywordID: return 0;
	case ValueType::Node: return 0;
	case ValueType::InbuiltFunc: return 0;
	case ValueType::Reference: return valueRef->count();
	case ValueType::File: return 0;
	case ValueType::Command: return 0;
	default: break;
	}
	return 0;
}

void Value::clear()
{
	type = ValueType::Undefined;
	file.reset();
	valueString.clear();
	arr.clear();
	map.clear();
}

Value &Value::deref()
{
	if ( type == ValueType::Reference )
		return *valueRef;
	return *this;
}

const Value &Value::deref() const 
{
	if ( type == ValueType::Reference )
		return *valueRef;
	return *this;
}

void Value::unfold()
{
	if ( type != ValueType::Reference )
		return;

	// Deref before changing the type
	const Value &r = deref();

	// Make sure its not considered reference, so the overloaded assignment operator
	// will assign directly to this Value
	type = ValueType::Undefined;

	// Copy the data to this value
	*this = r;
}

bool operator == ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 == r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 == r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 == r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 == r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return false;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return false;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return false;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return false;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return l.valueString == r.valueString;
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_COMPARITOR, "Unhandled value '==' types( {}, {} )", l.type, r.type );
}

bool operator != ( const Value &lhs, const Value &rhs )
{
	return !( lhs == rhs );
}

bool operator < ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 < r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 < r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 < r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 < r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return l.valueI32 < static_cast<i32>( stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return static_cast<i32>( stoll_i64( l.valueString ) ) < r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return l.valueI64 < stoll_i64( r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return stoll_i64( l.valueString ) < r.valueI64;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return stoll_i64( l.valueString ) < stoll_i64( r.valueString );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '<' types( {}, {} )", l.type, r.type );
}

bool operator > ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 > r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 > r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 > r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 > r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return l.valueI32 > static_cast<i32>( stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return static_cast<i32>( stoll_i64( l.valueString ) ) > r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return l.valueI64 > stoll_i64( r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return stoll_i64( l.valueString ) > r.valueI64;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return stoll_i64( l.valueString ) > stoll_i64( r.valueString );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '>' types( {}, {} )", l.type, r.type );
}

bool operator <= ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 <= r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 <= r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 <= r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 <= r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return l.valueI32 <= static_cast<i32>( stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return static_cast<i32>( stoll_i64( l.valueString ) ) <= r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return l.valueI64 <= stoll_i64( r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return stoll_i64( l.valueString ) <= r.valueI64;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return stoll_i64( l.valueString ) <= stoll_i64( r.valueString );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '<=' types( {}, {} )", l.type, r.type );
}

bool operator >= ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 >= r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 >= r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 >= r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 >= r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return l.valueI32 >= static_cast<i32>( stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return static_cast<i32>( stoll_i64( l.valueString ) ) >= r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return l.valueI64 >= stoll_i64( r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return stoll_i64( l.valueString ) >= r.valueI64;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return stoll_i64( l.valueString ) >= stoll_i64( r.valueString );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '>=' types( {}, {} )", l.type, r.type );
}

Value operator - ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 - r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 - r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 - r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 - r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return l.valueI32 - static_cast<i32>( stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) - r.valueI32 );
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return l.valueI64 - stoll_i64( r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return std::to_string( stoll_i64( l.valueString ) - r.valueI64 );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return std::to_string( stoll_i64( l.valueString ) - stoll_i64( r.valueString ) );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '-' types( {}, {} )", l.type, r.type );
}

Value & operator -= ( Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			lhs = l.valueI32 - r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			lhs = l.valueI32 - r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			lhs = l.valueI64 - r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			lhs = l.valueI64 - r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		lhs = l.valueI32 - static_cast<i32>( stoll_i64( r.valueString ) ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		lhs = std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) - r.valueI32 ); break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		lhs = l.valueI64 - stoll_i64( r.valueString ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		lhs = std::to_string( stoll_i64( l.valueString ) - r.valueI64 ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	lhs = std::to_string( stoll_i64( l.valueString ) - stoll_i64( r.valueString ) ); break;
	default:
		value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '-=' types( {}, {} )", l.type, r.type );
	}

	return lhs;
}

Value operator + ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 + r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 + r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 + r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 + r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return l.valueI32 + static_cast<i32>( stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) + r.valueI32 );
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return l.valueI64 + stoll_i64( r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return std::to_string( stoll_i64( l.valueString ) + r.valueI64 );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return std::to_string( stoll_i64( l.valueString ) + stoll_i64( r.valueString ) );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '+' types( {}, {} )", l.type, r.type );
}

Value & operator += ( Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			lhs = l.valueI32 + r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			lhs = l.valueI32 + r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			lhs = l.valueI64 + r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			lhs = l.valueI64 + r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		lhs = l.valueI32 + static_cast<i32>( stoll_i64( r.valueString ) ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		lhs = std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) + r.valueI32 ); break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		lhs = l.valueI64 + stoll_i64( r.valueString ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		lhs = std::to_string( stoll_i64( l.valueString ) + r.valueI64 ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	lhs = std::to_string( stoll_i64( l.valueString ) + stoll_i64( r.valueString ) ); break;
	default:
		value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '+=' types( {}, {} )", l.type, r.type );
	}

	return lhs;
}

Value operator / ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 / r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 / r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 / r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 / r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return l.valueI32 / static_cast<i32>( stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) / r.valueI32 );
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return l.valueI64 / stoll_i64( r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return std::to_string( stoll_i64( l.valueString ) / r.valueI64 );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return std::to_string( stoll_i64( l.valueString ) / stoll_i64( r.valueString ) );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '/' types( {}, {} )", l.type, r.type );
}

Value & operator /= ( Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			lhs = l.valueI32 / r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			lhs = l.valueI32 / r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			lhs = l.valueI64 / r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			lhs = l.valueI64 / r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		lhs = l.valueI32 / static_cast<i32>( stoll_i64( r.valueString ) ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		lhs = std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) / r.valueI32 ); break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		lhs = l.valueI64 / stoll_i64( r.valueString ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		lhs = std::to_string( stoll_i64( l.valueString ) / r.valueI64 ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	lhs = std::to_string( stoll_i64( l.valueString ) / stoll_i64( r.valueString ) ); break;
	default:
		value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '/=' types( {}, {} )", l.type, r.type );
	}

	return lhs;
}

Value operator * ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 * r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 * r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 * r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 * r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return l.valueI32 * static_cast<i32>( stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) * r.valueI32 );
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return l.valueI64 * stoll_i64( r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return std::to_string( stoll_i64( l.valueString ) * r.valueI64 );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return std::to_string( stoll_i64( l.valueString ) * stoll_i64( r.valueString ) );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '*' types( {}, {} )", l.type, r.type );
}

Value & operator *= ( Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			lhs = l.valueI32 * r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			lhs = l.valueI32 * r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			lhs = l.valueI64 * r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			lhs = l.valueI64 * r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		lhs = l.valueI32 * static_cast<i32>( stoll_i64( r.valueString ) ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		lhs = std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) * r.valueI32 ); break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		lhs = l.valueI64 * stoll_i64( r.valueString ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		lhs = std::to_string( stoll_i64( l.valueString ) * r.valueI64 ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	lhs = std::to_string( stoll_i64( l.valueString ) * stoll_i64( r.valueString ) ); break;
	default:
		value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '(=' types( {}, {} )", l.type, r.type );
	}

	return lhs;
}

Value operator & ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 & r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 & r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 & r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 & r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return l.valueI32 & static_cast<i32>( stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) & r.valueI32 );
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return l.valueI64 & stoll_i64( r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return std::to_string( stoll_i64( l.valueString ) & r.valueI64 );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return std::to_string( stoll_i64( l.valueString ) & stoll_i64( r.valueString ) );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '&' types( {}, {} )", l.type, r.type );
}

Value & operator &= ( Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			lhs = l.valueI32 & r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			lhs = l.valueI32 & r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			lhs = l.valueI64 & r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			lhs = l.valueI64 & r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		lhs = l.valueI32 & static_cast<i32>( stoll_i64( r.valueString ) ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		lhs = std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) & r.valueI32 ); break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		lhs = l.valueI64 & stoll_i64( r.valueString ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		lhs = std::to_string( stoll_i64( l.valueString ) & r.valueI64 ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	lhs = std::to_string( stoll_i64( l.valueString ) & stoll_i64( r.valueString ) ); break;
	default:
		value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '&=' types( {}, {} )", l.type, r.type );
	}

	return lhs;
}

Value operator | ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 | r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 | r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 | r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 | r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return l.valueI32 | static_cast<i32>( stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) | r.valueI32 );
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return l.valueI64 | stoll_i64( r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return std::to_string( stoll_i64( l.valueString ) | r.valueI64 );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return std::to_string( stoll_i64( l.valueString ) | stoll_i64( r.valueString ) );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '|' types( {}, {} )", l.type, r.type );
}

Value & operator |= ( Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			lhs = l.valueI32 | r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			lhs = l.valueI32 | r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			lhs = l.valueI64 | r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			lhs = l.valueI64 | r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		lhs = l.valueI32 | static_cast<i32>( stoll_i64( r.valueString ) ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		lhs = std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) | r.valueI32 ); break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		lhs = l.valueI64 | stoll_i64( r.valueString ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		lhs = std::to_string( stoll_i64( l.valueString ) | r.valueI64 ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	lhs = std::to_string( stoll_i64( l.valueString ) | stoll_i64( r.valueString ) ); break;
	default:
		value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '|=' types( {}, {} )", l.type, r.type );
	}

	return lhs;
}

Value operator ^ ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 ^ r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 ^ r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 ^ r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 ^ r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return l.valueI32 ^ static_cast<i32>( stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) ^ r.valueI32 );
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return l.valueI64 ^ stoll_i64( r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return std::to_string( stoll_i64( l.valueString ) ^ r.valueI64 );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return std::to_string( stoll_i64( l.valueString ) ^ stoll_i64( r.valueString ) );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '^' types( {}, {} )", l.type, r.type );
}

Value & operator ^= ( Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			lhs = l.valueI32 ^ r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			lhs = l.valueI32 ^ r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			lhs = l.valueI64 ^ r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			lhs = l.valueI64 ^ r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		lhs = l.valueI32 ^ static_cast<i32>( stoll_i64( r.valueString ) ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		lhs = std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) ^ r.valueI32 ); break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		lhs = l.valueI64 ^ stoll_i64( r.valueString ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		lhs = std::to_string( stoll_i64( l.valueString ) ^ r.valueI64 ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	lhs = std::to_string( stoll_i64( l.valueString ) ^ stoll_i64( r.valueString ) ); break;
	default:
		value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '^=' types( {}, {} )", l.type, r.type );
	}

	return lhs;
}

Value operator % ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			return l.valueI32 % r.valueI32;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			return l.valueI32 % r.valueI64;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			return l.valueI64 % r.valueI32;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			return l.valueI64 % r.valueI64;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		return l.valueI32 % static_cast<i32>( stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		return std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) % r.valueI32 );
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		return l.valueI64 % stoll_i64( r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		return std::to_string( stoll_i64( l.valueString ) % r.valueI64 );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	return std::to_string( stoll_i64( l.valueString ) % stoll_i64( r.valueString ) );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '%' types( {}, {} )", l.type, r.type );
}

Value & operator %= ( Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):			lhs = l.valueI32 % r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):			lhs = l.valueI32 % r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):			lhs = l.valueI64 % r.valueI32; break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):			lhs = l.valueI64 % r.valueI64; break;
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):		lhs = l.valueI32 % static_cast<i32>( stoll_i64( r.valueString ) ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):		lhs = std::to_string( static_cast<i32>( stoll_i64( l.valueString ) ) % r.valueI32 ); break;
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):		lhs = l.valueI64 % stoll_i64( r.valueString ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):		lhs = std::to_string( stoll_i64( l.valueString ) % r.valueI64 ); break;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):	lhs = std::to_string( stoll_i64( l.valueString ) % stoll_i64( r.valueString ) ); break;
	default:
		value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '%=' types( {}, {} )", l.type, r.type );
	}

	return lhs;
}

ToIntResult to_int( i32 *value, char const *str, char **endOut, i32 base )
{
	i64 v;
	ToIntResult result = to_int( &v, str, endOut, base );
	if ( result != ToIntResult::Success )
		return result;
	if ( v > INT32_MAX )
		return ToIntResult::Overflow;
	if ( v < INT32_MIN )
		return ToIntResult::Underflow;
	*value = static_cast<i32>( v );
	return ToIntResult::Success;
}

ToIntResult to_int( u32 *value, char const *str, char **endOut, i32 base )
{
	u64 v;
	ToIntResult result = to_int( &v, str, endOut, base );
	if ( result != ToIntResult::Success )
		return result;
	if ( v > UINT32_MAX )
		return ToIntResult::Overflow;
	*value = static_cast<u32>( v );
	return ToIntResult::Success;
}

ToIntResult to_int( i64 *value, char const *str, char **endOut, i32 base )
{
	char *end;
	errno = 0;
	i64 l = std::strtoll( str, &end, base );
	if ( endOut )
		*endOut = end;
	if ( errno == ERANGE && l == LLONG_MAX )
		return ToIntResult::Overflow;
	if ( errno == ERANGE && l == LLONG_MIN )
		return ToIntResult::Underflow;
	if ( end == str )
		return ToIntResult::Failed;
	*value = l;
	return ToIntResult::Success;
}

ToIntResult to_int( u64 *value, char const *str, char **endOut, i32 base )
{
	char *end;
	errno = 0;
	if ( *str == '-' )
		return ToIntResult::Underflow;
	u64 l = std::strtoull( str, &end, base );
	if ( endOut )
		*endOut = end;
	if ( errno == ERANGE && l == ULLONG_MAX )
		return ToIntResult::Overflow;
	if ( end == str )
		return ToIntResult::Failed;
	*value = l;
	return ToIntResult::Success;
}

static ToIntResult parse_prefixed_integer( char const *str, i32 base, u64 limit, u64 *valueOut, char **endOut )
{
	char const *cursor = str;
	u64 value = 0;

	while ( true )
	{
		char c = *cursor;
		i32 digit = -1;

		if ( c >= '0' && c <= '9' )
			digit = c - '0';
		else if ( c >= 'a' && c <= 'f' )
			digit = c - 'a' + 10;
		else if ( c >= 'A' && c <= 'F' )
			digit = c - 'A' + 10;

		if ( digit < 0 || digit >= base )
			break;

		u64 udigit = static_cast<u64>( digit );
		if ( value > ( limit - udigit ) / static_cast<u64>( base ) )
			return ToIntResult::Overflow;

		value = value * static_cast<u64>( base ) + udigit;
		++cursor;
	}

	if ( cursor == str )
		return ToIntResult::Failed;

	if ( endOut )
		*endOut = const_cast<char *>( cursor );
	*valueOut = value;
	return ToIntResult::Success;
}

ToIntResult parse_integer_literal( i32 *value, char const *str, char **endOut )
{
	i64 v;
	ToIntResult result = parse_integer_literal( &v, str, endOut );
	if ( result != ToIntResult::Success )
		return result;
	if ( v > INT32_MAX )
		return ToIntResult::Overflow;
	if ( v < INT32_MIN )
		return ToIntResult::Underflow;
	*value = static_cast<i32>( v );
	return ToIntResult::Success;
}

ToIntResult parse_integer_literal( i64 *value, char const *str, char **endOut )
{
	char const *cursor = str;
	while ( std::isspace( static_cast<unsigned char>( *cursor ) ) )
		++cursor;

	bool negative = false;
	if ( *cursor == '-' )
	{
		negative = true;
		++cursor;
	}
	else if ( *cursor == '+' )
	{
		++cursor;
	}

	i32 base = 0;
	if ( cursor[ 0 ] == '0' && ( cursor[ 1 ] == 'x' || cursor[ 1 ] == 'X' ) )
		base = 16;
	else if ( cursor[ 0 ] == '0' && ( cursor[ 1 ] == 'b' || cursor[ 1 ] == 'B' ) )
		base = 2;

	if ( base == 0 )
		return to_int( value, str, endOut, 0 );

	u64 limit = negative ? static_cast<u64>( LLONG_MAX ) + 1 : static_cast<u64>( LLONG_MAX );
	u64 magnitude;
	char *end;
	ToIntResult result = parse_prefixed_integer( cursor + 2, base, limit, &magnitude, &end );
	if ( result != ToIntResult::Success )
	{
		if ( result == ToIntResult::Overflow )
			return negative ? ToIntResult::Underflow : ToIntResult::Overflow;
		return result;
	}

	if ( endOut )
		*endOut = end;

	if ( negative )
	{
		if ( magnitude == static_cast<u64>( LLONG_MAX ) + 1 )
			*value = LLONG_MIN;
		else
			*value = -static_cast<i64>( magnitude );
	}
	else
	{
		*value = static_cast<i64>( magnitude );
	}

	return ToIntResult::Success;
}