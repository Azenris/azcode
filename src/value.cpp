
#include <iostream>
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <limits>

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

[[nodiscard]] static f64 stod_f64( const std::string &str )
{
	char *end = nullptr;
	errno = 0;
	f64 value = std::strtod( str.c_str(), &end );
	if ( end == str.c_str() || *end != '\0' || errno == ERANGE )
		value_fatal( RESULT_CODE_VALUE_CANNOT_CONVERT, "Could not convert value to f64 ( {} ).", str );
	return value;
}

[[nodiscard]] static i64 value_as_i64( const Value &value )
{
	return value.type == ValueType::NumberI64 ? value.valueI64 : static_cast<i64>( value.valueI32 );
}

[[nodiscard]] static f64 value_as_f64( const Value &value )
{
	switch ( value.type )
	{
	case ValueType::NumberI32: return static_cast<f64>( value.valueI32 );
	case ValueType::NumberI64: return static_cast<f64>( value.valueI64 );
	case ValueType::NumberF64: return value.valueF64;
	default: break;
	}

	value_fatal( RESULT_CODE_VALUE_CANNOT_CONVERT, "Could not convert value to f64." );
}

template <typename T>
[[nodiscard]] static std::string arithmetic_result_to_string( T value )
{
	return std::format( "{}", value );
}

template <typename Op>
[[nodiscard]] static Value apply_arithmetic( const Value &l, const Value &r, Op op, const char *symbol )
{
	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):
		return arithmetic_result_to_string( op( stoll_i64( l.valueString ), stoll_i64( r.valueString ) ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):
		return arithmetic_result_to_string( op( static_cast<i32>( stoll_i64( l.valueString ) ), r.valueI32 ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):
		return arithmetic_result_to_string( op( stoll_i64( l.valueString ), r.valueI64 ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberF64 ):
		return arithmetic_result_to_string( op( stod_f64( l.valueString ), r.valueF64 ) );
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):
		return op( l.valueI32, static_cast<i32>( stoll_i64( r.valueString ) ) );
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):
		return op( l.valueI64, stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::NumberF64, ValueType::StringLiteral ):
		return op( l.valueF64, stod_f64( r.valueString ) );

	case TYPE_PAIR( ValueType::NumberF64, ValueType::NumberF64 ):
	case TYPE_PAIR( ValueType::NumberF64, ValueType::NumberI32 ):
	case TYPE_PAIR( ValueType::NumberF64, ValueType::NumberI64 ):
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberF64 ):
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberF64 ):
		return op( value_as_f64( l ), value_as_f64( r ) );

	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):
		return op( value_as_i64( l ), value_as_i64( r ) );

	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):
		return op( l.valueI32, r.valueI32 );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '{}' types( {}, {} )", symbol, l.type, r.type );
}

template <typename Op>
[[nodiscard]] static bool apply_relational( const Value &l, const Value &r, Op op, const char *symbol )
{
	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):
		return op( stoll_i64( l.valueString ), stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):
		return op( static_cast<i32>( stoll_i64( l.valueString ) ), r.valueI32 );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):
		return op( stoll_i64( l.valueString ), r.valueI64 );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberF64 ):
		return op( stod_f64( l.valueString ), r.valueF64 );
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):
		return op( l.valueI32, static_cast<i32>( stoll_i64( r.valueString ) ) );
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):
		return op( l.valueI64, stoll_i64( r.valueString ) );
	case TYPE_PAIR( ValueType::NumberF64, ValueType::StringLiteral ):
		return op( l.valueF64, stod_f64( r.valueString ) );

	case TYPE_PAIR( ValueType::NumberF64, ValueType::NumberF64 ):
	case TYPE_PAIR( ValueType::NumberF64, ValueType::NumberI32 ):
	case TYPE_PAIR( ValueType::NumberF64, ValueType::NumberI64 ):
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberF64 ):
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberF64 ):
		return op( value_as_f64( l ), value_as_f64( r ) );

	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):
		return op( value_as_i64( l ), value_as_i64( r ) );

	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):
		return op( l.valueI32, r.valueI32 );
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled value '{}' types( {}, {} )", symbol, l.type, r.type );
}

Value::Value( ValueType type )
	: type( type )
	, scope( SCOPE_NONE )
{
	switch ( type )
	{
	case ValueType::Struct:
		map[ "parent"_k ] = nullptr;
		map[ "count"_k ] = Value( BuiltinFunctionID::Count );
		break;

	case ValueType::Arr:
		map[ "count"_k ] = Value( BuiltinFunctionID::Count );
		map[ "push"_k ] = Value( BuiltinFunctionID::ArrPush );
		map[ "pop"_k ] = Value( BuiltinFunctionID::ArrPop );
		map[ "sort"_k ] = Value( BuiltinFunctionID::ArrSort );
		map[ "tally"_k ] = Value( BuiltinFunctionID::ArrTally );
		break;

	case ValueType::Binary:
		map[ "count"_k ] = Value( BuiltinFunctionID::Count );
		break;

	default:
		break;
	}
}

Value::Value( Value &&rhs ) noexcept
	: type( rhs.type )
	, scope( rhs.scope )
	, file( std::move( rhs.file ) )
	, valueString( std::move( rhs.valueString ) )
	, arr( std::move( rhs.arr ) )
	, binary( std::move( rhs.binary ) )
	, map( std::move( rhs.map ) )
	, returnUse( rhs.returnUse )
{
	switch ( type )
	{
	case ValueType::TokenID: tokenID = rhs.tokenID; break;
	case ValueType::KeywordID: keywordID = rhs.keywordID; break;
	case ValueType::NumberI32: valueI32 = rhs.valueI32; break;
	case ValueType::NumberI64: valueI64 = rhs.valueI64; break;
	case ValueType::NumberF64: valueF64 = rhs.valueF64; break;
	case ValueType::Node: valueNode = rhs.valueNode; break;
	case ValueType::InbuiltFunc: valueInbuiltFunc = rhs.valueInbuiltFunc; break;
	case ValueType::Reference: valueRef = rhs.valueRef; break;
	case ValueType::File: break;
	case ValueType::Command: keywordID = rhs.keywordID; break;
	case ValueType::DirectoryEntry: directoryEntryType = rhs.directoryEntryType; break;
	default: break;
	}

	rhs.clear();

	for ( auto &entry : map )
		entry.second.update_parent( this );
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
	case ValueType::NumberF64: l.valueF64 = r.valueF64; break;
	case ValueType::Node: l.valueNode = r.valueNode; break;
	case ValueType::InbuiltFunc: l.valueInbuiltFunc = r.valueInbuiltFunc; break;
	case ValueType::Reference: l.valueRef = r.valueRef; break;
	case ValueType::File: break;
	case ValueType::Command: l.keywordID = r.keywordID; break;
	case ValueType::DirectoryEntry: l.directoryEntryType = r.directoryEntryType; break;
	default: break;
	}

	l.file = r.file;
	l.valueString = r.valueString;
	l.arr = r.arr;
	l.binary = r.binary;
	l.map = r.map;
	l.returnUse = r.returnUse;

	for ( auto &entry : l.map )
		entry.second.update_parent( &l );

	return *this;
}

Value & Value::operator = ( Value &&rhs ) noexcept
{
	if ( this == &rhs )
		return *this;

	if ( rhs.type == ValueType::Reference )
		return *this = static_cast<const Value &>( rhs );

	Value &l = deref();
	if ( &l == &rhs )
		return *this;

	l.type = rhs.type;

	switch ( l.type )
	{
	case ValueType::TokenID: l.tokenID = rhs.tokenID; break;
	case ValueType::KeywordID: l.keywordID = rhs.keywordID; break;
	case ValueType::NumberI32: l.valueI32 = rhs.valueI32; break;
	case ValueType::NumberI64: l.valueI64 = rhs.valueI64; break;
	case ValueType::NumberF64: l.valueF64 = rhs.valueF64; break;
	case ValueType::Node: l.valueNode = rhs.valueNode; break;
	case ValueType::InbuiltFunc: l.valueInbuiltFunc = rhs.valueInbuiltFunc; break;
	case ValueType::Reference: l.valueRef = rhs.valueRef; break;
	case ValueType::File: break;
	case ValueType::Command: l.keywordID = rhs.keywordID; break;
	case ValueType::DirectoryEntry: l.directoryEntryType = rhs.directoryEntryType; break;
	default: break;
	}

	l.file = std::move( rhs.file );
	l.valueString = std::move( rhs.valueString );
	l.arr = std::move( rhs.arr );
	l.binary = std::move( rhs.binary );
	l.map = std::move( rhs.map );
	l.returnUse = rhs.returnUse;

	rhs.clear();

	for ( auto &entry : l.map )
		entry.second.update_parent( &l );

	return *this;
}

Value Value::operator [] ( i64 index )
{
	if ( type == ValueType::Reference )
		return (*this->valueRef)[ index ];

	if ( type == ValueType::Binary )
	{
		if ( index < 0 || index >= static_cast<i64>( binary.size() ) )
			value_fatal( RESULT_CODE_VALUE_SUBSCRIPT_OUT_OF_RANGE, "Attempting to access subscript of value out of bounds[ {} ]. ( {} ).", index, *this );

		return static_cast<i64>( binary[ static_cast<std::size_t>( index ) ] );
	}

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

	Value &value = map[ "parent"_k ];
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
	case ValueType::NumberF64: return valueF64 != 0.0;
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
	case ValueType::DirectoryEntry: return true;
	case ValueType::Binary: return !binary.empty();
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
	case ValueType::NumberF64: return static_cast<i32>( valueF64 );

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
	case ValueType::NumberF64: return static_cast<i64>( valueF64 );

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

f64 Value::get_as_f64( Interpreter *interpreter, Node *node )
{
	switch ( type )
	{
	case ValueType::Undefined: return 0.0;
	case ValueType::NumberI32: return static_cast<f64>( valueI32 );
	case ValueType::NumberI64: return static_cast<f64>( valueI64 );
	case ValueType::NumberF64: return valueF64;

	case ValueType::StringLiteral:
		{
			if ( valueString.empty() )
				return 0.0;
			char *end = nullptr;
			errno = 0;
			f64 result = std::strtod( valueString.c_str(), &end );
			if ( end != valueString.c_str() && *end == '\0' && errno != ERANGE )
				return result;
		}
		break;

	case ValueType::Reference:
		return valueRef->get_as_f64( interpreter, node );

	case ValueType::File:
		return file && file->is_open();

	default:
		break;
	}

	value_fatal( RESULT_CODE_VALUE_CANNOT_CONVERT, interpreter, node, "Cannot convert from {} to f64.", *this );
}

std::string Value::get_as_string( Interpreter *interpreter, Node *node )
{
	switch ( type )
	{
	case ValueType::Undefined: return "Undefined";
	case ValueType::NumberI32: return std::format( "{}", valueI32 );
	case ValueType::NumberI64: return std::format( "{}", valueI64 );
	case ValueType::NumberF64: return std::format( "{}", valueF64 );
	case ValueType::StringLiteral: return valueString;
	case ValueType::Reference: return valueRef->get_as_string( interpreter, node );
	case ValueType::File: return valueString;
	case ValueType::DirectoryEntry: return valueString;
	default: break;
	}

	value_fatal( RESULT_CODE_VALUE_CANNOT_CONVERT, interpreter, node, "Cannot convert from {} to string.", *this );
}

static bool value_read_file_bytes( const Value &source, std::vector<u8> &out )
{
	if ( !source.file || !source.file->is_open() )
		return false;

	std::fstream &stream = *source.file;
	stream.flush();

	std::streampos oldPos = stream.tellg();
	bool readOk = false;

	if ( oldPos != std::streampos( -1 ) )
	{
		stream.clear();
		stream.seekg( 0, std::ios::beg );
		if ( stream )
		{
			out.clear();
			char buffer[ 16384 ];
			bool failed = false;

			while ( stream )
			{
				stream.read( buffer, static_cast<std::streamsize>( sizeof( buffer ) ) );
				const std::streamsize count = stream.gcount();
				if ( count > 0 )
				{
					const std::size_t size = static_cast<std::size_t>( count );
					out.insert( out.end(), reinterpret_cast<const u8 *>( buffer ), reinterpret_cast<const u8 *>( buffer ) + size );
				}
				else if ( stream.fail() && !stream.eof() )
				{
					failed = true;
					break;
				}
			}

			readOk = !failed;
			stream.clear();
			stream.seekg( oldPos, std::ios::beg );
		}
	}

	// A write-only stream has no readable get area, so reopen by name when needed.
	if ( !readOk || out.empty() )
	{
		std::ifstream file( source.valueString, std::ios::binary );
		if ( file.is_open() )
		{
			out.clear();
			char buffer[ 16384 ];
			while ( file )
			{
				file.read( buffer, static_cast<std::streamsize>( sizeof( buffer ) ) );
				const std::streamsize count = file.gcount();
				if ( count > 0 )
				{
					const std::size_t size = static_cast<std::size_t>( count );
					out.insert( out.end(), reinterpret_cast<const u8 *>( buffer ), reinterpret_cast<const u8 *>( buffer ) + size );
				}
			}

			return true;
		}
	}

	return readOk;
}

bool value_read_bytes( Interpreter *interpreter, Node *node, ValueBytes &out )
{
	Value &source = out.value.deref();

	switch ( source.type )
	{
	case ValueType::StringLiteral:
		out.data = reinterpret_cast<const u8 *>( source.valueString.data() );
		out.size = source.valueString.size();
		return true;

	case ValueType::Binary:
		out.data = source.binary.data();
		out.size = source.binary.size();
		return true;

	case ValueType::Arr:
		out.storage.clear();
		out.storage.reserve( source.arr.size() );
		for ( Value &entry : source.arr )
		{
			Value &byteValue = entry.deref();
			out.storage.push_back( static_cast<u8>( byteValue.get_as_i64( interpreter, node ) & 0xff ) );
		}
		out.data = out.storage.data();
		out.size = out.storage.size();
		return true;

	case ValueType::File:
		if ( !value_read_file_bytes( source, out.storage ) )
			return false;
		out.data = out.storage.data();
		out.size = out.storage.size();
		return true;

	default:
		return false;
	}
}

using ValueRoundingFunction = f64 (*)( f64 );

static Value value_rounding_result( f64 result )
{
	constexpr f64 I64LowerBound = static_cast<f64>( std::numeric_limits<i64>::lowest() );
	constexpr f64 I64UpperBoundExclusive = -I64LowerBound;
	if ( result >= I64LowerBound && result < I64UpperBoundExclusive )
		return static_cast<i64>( result );
	return result;
}

static Value value_rounding( Value &value, Interpreter *interpreter, Node *node, ValueRoundingFunction func )
{
	Value &deref = value.deref();
	if ( deref.type == ValueType::NumberI32 )
		return static_cast<i64>( deref.valueI32 );
	if ( deref.type == ValueType::NumberI64 )
		return deref.valueI64;
	return value_rounding_result( func( deref.get_as_f64( interpreter, node ) ) );
}

Value Value::abs( Interpreter *interpreter, Node *node )
{
	Value &value = deref();

	if ( value.type == ValueType::NumberI32 )
	{
		i64 number = value.valueI32;
		return number < 0 ? -number : number;
	}
	if ( value.type == ValueType::NumberI64 )
	{
		i64 number = value.valueI64;
		if ( number >= 0 )
			return number;
		if ( number == std::numeric_limits<i64>::lowest() )
			return std::fabs( static_cast<f64>( number ) );
		return -number;
	}

	return std::fabs( value.get_as_f64( interpreter, node ) );
}

Value Value::ceil( Interpreter *interpreter, Node *node )
{
	return value_rounding( *this, interpreter, node, static_cast<ValueRoundingFunction>( std::ceil ) );
}

Value Value::floor( Interpreter *interpreter, Node *node )
{
	return value_rounding( *this, interpreter, node, static_cast<ValueRoundingFunction>( std::floor ) );
}

Value Value::round( Interpreter *interpreter, Node *node )
{
	return value_rounding( *this, interpreter, node, static_cast<ValueRoundingFunction>( std::round ) );
}

Value Value::trunc( Interpreter *interpreter, Node *node )
{
	return value_rounding( *this, interpreter, node, static_cast<ValueRoundingFunction>( std::trunc ) );
}

Value Value::frac( Interpreter *interpreter, Node *node )
{
	f64 number = get_as_f64( interpreter, node );
	return number - std::trunc( number );
}

Value Value::sign( Interpreter *interpreter, Node *node )
{
	Value &value = deref();

	if ( value.type == ValueType::NumberI32 )
		return static_cast<i64>( value.valueI32 > 0 ? 1 : value.valueI32 < 0 ? -1 : 0 );
	if ( value.type == ValueType::NumberI64 )
		return static_cast<i64>( value.valueI64 > 0 ? 1 : value.valueI64 < 0 ? -1 : 0 );

	f64 number = value.get_as_f64( interpreter, node );
	if ( std::isnan( number ) )
		return static_cast<i64>( 0 );
	return static_cast<i64>( number > 0 ? 1 : number < 0 ? -1 : 0 );
}

Value Value::sqrt( Interpreter *interpreter, Node *node )
{
	return std::sqrt( get_as_f64( interpreter, node ) );
}

Value Value::cbrt( Interpreter *interpreter, Node *node )
{
	return std::cbrt( get_as_f64( interpreter, node ) );
}

Value Value::exp( Interpreter *interpreter, Node *node )
{
	return std::exp( get_as_f64( interpreter, node ) );
}

Value Value::exp2( Interpreter *interpreter, Node *node )
{
	return std::exp2( get_as_f64( interpreter, node ) );
}

Value Value::log( Interpreter *interpreter, Node *node )
{
	return std::log( get_as_f64( interpreter, node ) );
}

Value Value::log10( Interpreter *interpreter, Node *node )
{
	return std::log10( get_as_f64( interpreter, node ) );
}

Value Value::log2( Interpreter *interpreter, Node *node )
{
	return std::log2( get_as_f64( interpreter, node ) );
}

Value Value::sin( Interpreter *interpreter, Node *node )
{
	return std::sin( get_as_f64( interpreter, node ) );
}

Value Value::cos( Interpreter *interpreter, Node *node )
{
	return std::cos( get_as_f64( interpreter, node ) );
}

Value Value::tan( Interpreter *interpreter, Node *node )
{
	return std::tan( get_as_f64( interpreter, node ) );
}

Value Value::asin( Interpreter *interpreter, Node *node )
{
	return std::asin( get_as_f64( interpreter, node ) );
}

Value Value::acos( Interpreter *interpreter, Node *node )
{
	return std::acos( get_as_f64( interpreter, node ) );
}

Value Value::atan( Interpreter *interpreter, Node *node )
{
	return std::atan( get_as_f64( interpreter, node ) );
}

Value Value::sinh( Interpreter *interpreter, Node *node )
{
	return std::sinh( get_as_f64( interpreter, node ) );
}

Value Value::cosh( Interpreter *interpreter, Node *node )
{
	return std::cosh( get_as_f64( interpreter, node ) );
}

Value Value::tanh( Interpreter *interpreter, Node *node )
{
	return std::tanh( get_as_f64( interpreter, node ) );
}

i64 Value::count() const
{
	switch ( type )
	{
	case ValueType::Undefined: return 0;
	case ValueType::NumberI32: return 0;
	case ValueType::NumberI64: return 0;
	case ValueType::NumberF64: return 0;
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
	case ValueType::DirectoryEntry: return 0;
	case ValueType::Binary: return binary.size();
	default: break;
	}
	return 0;
}

void Value::clear()
{
	type = ValueType::Undefined;
	file.reset();
	std::string().swap( valueString );
	std::vector<Value>().swap( arr );
	std::vector<u8>().swap( binary );
	std::unordered_map<StringKey, Value, StringKeyHasher>().swap( map );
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

static bool value_binary_matches_string( const std::vector<u8> &binary, const std::string &str )
{
	if ( binary.size() != str.size() )
		return false;

	for ( std::size_t i = 0; i < binary.size(); ++i )
		if ( binary[ i ] != static_cast<u8>( str[ i ] ) )
			return false;

	return true;
}

bool operator == ( const Value &lhs, const Value &rhs )
{
	const Value &l = lhs.deref();
	const Value &r = rhs.deref();

	switch ( TYPE_PAIR( static_cast<i32>( l.type ), static_cast<i32>( r.type ) ) )
	{
	case TYPE_PAIR( ValueType::Binary, ValueType::Binary ):
		return l.binary == r.binary;
	case TYPE_PAIR( ValueType::Binary, ValueType::StringLiteral ):
		return value_binary_matches_string( l.binary, r.valueString );
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::Binary ):
		return value_binary_matches_string( r.binary, l.valueString );

	case TYPE_PAIR( ValueType::StringLiteral, ValueType::StringLiteral ):
		return l.valueString == r.valueString;
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI32 ):
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberI64 ):
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::NumberF64 ):
	case TYPE_PAIR( ValueType::NumberI32, ValueType::StringLiteral ):
	case TYPE_PAIR( ValueType::NumberI64, ValueType::StringLiteral ):
	case TYPE_PAIR( ValueType::NumberF64, ValueType::StringLiteral ):
		return false;

	case TYPE_PAIR( ValueType::NumberF64, ValueType::NumberF64 ):
	case TYPE_PAIR( ValueType::NumberF64, ValueType::NumberI32 ):
	case TYPE_PAIR( ValueType::NumberF64, ValueType::NumberI64 ):
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberF64 ):
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberF64 ):
		return value_as_f64( l ) == value_as_f64( r );

	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI64 ):
	case TYPE_PAIR( ValueType::NumberI64, ValueType::NumberI32 ):
	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI64 ):
		return value_as_i64( l ) == value_as_i64( r );

	case TYPE_PAIR( ValueType::NumberI32, ValueType::NumberI32 ):
		return l.valueI32 == r.valueI32;

	case TYPE_PAIR( ValueType::DirectoryEntry, ValueType::StringLiteral ):
	case TYPE_PAIR( ValueType::StringLiteral, ValueType::DirectoryEntry ):
		return l.valueString == r.valueString;
	case TYPE_PAIR( ValueType::DirectoryEntry, ValueType::DirectoryEntry ):
		return l.valueString == r.valueString && l.directoryEntryType == r.directoryEntryType;
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_COMPARITOR, "Unhandled value '==' types( {}, {} )", l.type, r.type );
}

bool operator != ( const Value &lhs, const Value &rhs )
{
	return !( lhs == rhs );
}

bool operator < ( const Value &lhs, const Value &rhs )
{
	return apply_relational( lhs.deref(), rhs.deref(), []( auto a, auto b ) { return a < b; }, "<" );
}

bool operator > ( const Value &lhs, const Value &rhs )
{
	return apply_relational( lhs.deref(), rhs.deref(), []( auto a, auto b ) { return a > b; }, ">" );
}

bool operator <= ( const Value &lhs, const Value &rhs )
{
	return apply_relational( lhs.deref(), rhs.deref(), []( auto a, auto b ) { return a <= b; }, "<=" );
}

bool operator >= ( const Value &lhs, const Value &rhs )
{
	return apply_relational( lhs.deref(), rhs.deref(), []( auto a, auto b ) { return a >= b; }, ">=" );
}

Value operator - ( const Value &value )
{
	const Value &r = value.deref();

	switch ( r.type )
	{
	case ValueType::NumberI32:
		return static_cast<i32>( -r.valueI32 );
	case ValueType::NumberI64:
		return -r.valueI64;
	case ValueType::NumberF64:
		return -r.valueF64;
	default:
		break;
	}

	value_fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, "Unhandled unary '-' value type( {} )", r.type );
}

Value operator - ( const Value &lhs, const Value &rhs )
{
	return apply_arithmetic( lhs.deref(), rhs.deref(), []( auto a, auto b ) { return a - b; }, "-" );
}

Value & operator -= ( Value &lhs, const Value &rhs )
{
	lhs = lhs - rhs;
	return lhs;
}

Value operator + ( const Value &lhs, const Value &rhs )
{
	return apply_arithmetic( lhs.deref(), rhs.deref(), []( auto a, auto b ) { return a + b; }, "+" );
}

Value & operator += ( Value &lhs, const Value &rhs )
{
	lhs = lhs + rhs;
	return lhs;
}

Value operator / ( const Value &lhs, const Value &rhs )
{
	return apply_arithmetic( lhs.deref(), rhs.deref(), []( auto a, auto b ) { return a / b; }, "/" );
}

Value & operator /= ( Value &lhs, const Value &rhs )
{
	lhs = lhs / rhs;
	return lhs;
}

Value operator * ( const Value &lhs, const Value &rhs )
{
	return apply_arithmetic( lhs.deref(), rhs.deref(), []( auto a, auto b ) { return a * b; }, "*" );
}

Value & operator *= ( Value &lhs, const Value &rhs )
{
	lhs = lhs * rhs;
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
	auto modulo = []( auto a, auto b )
	{
		if constexpr ( std::is_floating_point_v<std::decay_t<decltype( a )>> || std::is_floating_point_v<std::decay_t<decltype( b )>> )
			return std::fmod( a, b );
		else
			return a % b;
	};

	return apply_arithmetic( lhs.deref(), rhs.deref(), modulo, "%" );
}

Value & operator %= ( Value &lhs, const Value &rhs )
{
	lhs = lhs % rhs;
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