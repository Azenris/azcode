
#pragma once

#include <cstddef>
#include <vector>
#include <string>
#include <string_view>
#include <unordered_map>
#include <iosfwd>
#include <fstream>
#include <memory>
#include <type_traits>
#include <utility>

#include "types.h"
#include "console.h"
#include "ids.h"
#include "result_code.h"
#include "token_types.h"

struct Node;
struct Interpreter;

constexpr i32 TypeShift = 16;

#define TYPE_PAIR( t0, t1 ) ( ( static_cast<i32>( t0 ) << TypeShift ) | static_cast<i32>( t1 ) )

// Marks a value that is not owned by a live local scope.
constexpr i32 SCOPE_NONE = -1;

enum class ReturnUse
{
	Optional,
	MustUse,
	MustAssign,
};

constexpr u64 string_key_hash( std::string_view str )
{
	u64 hash = 14695981039346656037ull;
	for ( std::size_t i = 0; i < str.size(); ++i )
	{
		hash ^= static_cast<u8>( str[ i ] );
		hash *= 1099511628211ull;
	}
	return hash;
}

struct StringKeyLiteral
{
	u64 hash;
	std::string_view name;
};

consteval StringKeyLiteral operator ""_k( const char *str, std::size_t length )
{
	std::string_view name( str, length );
	return { string_key_hash( name ), name };
}

struct StringKey
{
	u64 hash = 0;
	std::string name;

	StringKey() = default;

	StringKey( const StringKeyLiteral &key )
		: hash( key.hash )
		, name( key.name )
	{
	}

	StringKey( const std::string &key )
		: hash( string_key_hash( key ) )
		, name( key )
	{
	}

	StringKey( std::string &&key )
		: hash( string_key_hash( key ) )
		, name( std::move( key ) )
	{
	}

	bool operator == ( const StringKey &rhs ) const
	{
		return hash == rhs.hash && name == rhs.name;
	}
};

struct StringKeyHasher
{
	std::size_t operator()( const StringKey &key ) const noexcept
	{
		return static_cast<std::size_t>( key.hash );
	}
};

struct Value
{
	using InBuiltFunc = Value (*)( Interpreter *interpreter, Value &self, Node *args );

	ValueType type;
	i32 scope;

	union
	{
		TokenID tokenID;
		KeywordID keywordID;
		i32 valueI32;
		i64 valueI64 = 0;
		f64 valueF64;
		Node *valueNode;
		Value *valueRef;
		i32 valueInbuiltFunc;
		DirectoryEntryType directoryEntryType;
	};

	std::shared_ptr<std::fstream> file;
	std::string valueString;
	std::vector<Value> arr;
	std::vector<u8> binary;
	std::unordered_map<StringKey, Value, StringKeyHasher> map;
	ReturnUse returnUse = ReturnUse::Optional;

	// -- --
	Value()
		: type( ValueType::Undefined )
		, scope( SCOPE_NONE )
	{
	}

	Value( ValueType type );

	Value( nullptr_t )
		: type( ValueType::Undefined )
		, scope( SCOPE_NONE )
	{
	}

	Value( i32 val )
		: type( ValueType::NumberI32 )
		, scope( SCOPE_NONE )
		, valueI32( val )
	{
	}

	Value( i64 val )
		: type( ValueType::NumberI64 )
		, scope( SCOPE_NONE )
		, valueI64( val )
	{
	}

	Value( f64 val )
		: type( ValueType::NumberF64 )
		, scope( SCOPE_NONE )
		, valueF64( val )
	{
	}

	Value( const std::string &str )
		: type( ValueType::StringLiteral )
		, scope( SCOPE_NONE )
		, valueString( str )
	{
	}

	Value( const char *str )
		: type( ValueType::StringLiteral )
		, scope( SCOPE_NONE )
		, valueString( str )
	{
	}

	Value( std::vector<u8> data )
		: Value( ValueType::Binary )
	{
		binary = std::move( data );
	}

	Value( TokenID tokenID, const char *str )
		: type( ValueType::TokenID )
		, scope( SCOPE_NONE )
		, tokenID( tokenID )
		, valueString( str )
	{
	}

	Value( KeywordID keywordID, const char *str )
		: type( ValueType::KeywordID )
		, scope( SCOPE_NONE )
		, keywordID( keywordID )
		, valueString( str )
	{
	}

	Value( KeywordID keywordID )
		: type( ValueType::Command )
		, scope( SCOPE_NONE )
		, keywordID( keywordID )
	{
	}

	Value( Node *node )
		: type( ValueType::Node )
		, scope( SCOPE_NONE )
		, valueNode( node )
	{
	}

	Value( BuiltinFunctionID builtinFunction )
		: type( ValueType::InbuiltFunc )
		, scope( SCOPE_NONE )
		, valueInbuiltFunc( static_cast<i32>( builtinFunction ) )
	{
	}

	Value( Value *value )
		: type( ValueType::Reference )
		, scope( SCOPE_NONE )
		, valueRef( value )
	{
	}

	Value( std::string &name, std::fstream &fileStream )
		: type( ValueType::File )
		, scope( SCOPE_NONE )
		, file( std::make_shared<std::fstream>() )
		, valueString( name )
	{
		*file = std::move( fileStream );
	}

	Value( const std::string &name, DirectoryEntryType entryType )
		: type( ValueType::DirectoryEntry )
		, scope( SCOPE_NONE )
		, directoryEntryType( entryType )
		, valueString( name )
	{
		map[ "name"_k ] = name;
	}

	Value( const Value &rhs ) = default;
	Value( Value &&rhs ) noexcept;
	Value & operator = ( const Value &rhs );
	Value & operator = ( Value &&rhs ) noexcept;
	[[nodiscard]] Value operator [] ( i64 index );

	void update_parent( Value *parent );
	[[nodiscard]] bool get_as_bool( Interpreter *interpreter, Node *node );
	[[nodiscard]] i32 get_as_i32( Interpreter *interpreter, Node *node );
	[[nodiscard]] i64 get_as_i64( Interpreter *interpreter, Node *node );
	[[nodiscard]] f64 get_as_f64( Interpreter *interpreter, Node *node );
	[[nodiscard]] std::string get_as_string( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value abs( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value ceil( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value floor( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value round( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value trunc( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value frac( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value sign( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value sqrt( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value cbrt( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value exp( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value exp2( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value log( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value log10( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value log2( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value sin( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value cos( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value tan( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value asin( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value acos( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value atan( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value sinh( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value cosh( Interpreter *interpreter, Node *node );
	[[nodiscard]] Value tanh( Interpreter *interpreter, Node *node );
	[[nodiscard]] i64 count() const;
	void clear();
	[[nodiscard]] Value &deref();
	[[nodiscard]] const Value &deref() const;
	void unfold();
};

struct ValueBytes
{
	Value value;
	std::vector<u8> storage;
	const u8 *data = nullptr;
	u64 size = 0;

	explicit ValueBytes( Value &&source )
		: value( std::move( source ) )
	{
	}
};

[[nodiscard]] bool operator == ( const Value &lhs, const Value &rhs );
[[nodiscard]] bool operator != ( const Value &lhs, const Value &rhs );
[[nodiscard]] bool value_read_bytes( Interpreter *interpreter, Node *node, ValueBytes &out );

[[nodiscard]] bool operator < ( const Value &lhs, const Value &rhs );
[[nodiscard]] bool operator > ( const Value &lhs, const Value &rhs );
[[nodiscard]] bool operator <= ( const Value &lhs, const Value &rhs );
[[nodiscard]] bool operator >= ( const Value &lhs, const Value &rhs );

[[nodiscard]] Value operator - ( const Value &value );
[[nodiscard]] Value operator - ( const Value &lhs, const Value &rhs );
Value & operator -= ( Value &lhs, const Value &rhs );
[[nodiscard]] Value operator + ( const Value &lhs, const Value &rhs );
Value & operator += ( Value &lhs, const Value &rhs );
[[nodiscard]] Value operator / ( const Value &lhs, const Value &rhs );
Value & operator /= ( Value &lhs, const Value &rhs );
[[nodiscard]] Value operator * ( const Value &lhs, const Value &rhs );
Value & operator *= ( Value &lhs, const Value &rhs );
[[nodiscard]] Value operator & ( const Value &lhs, const Value &rhs );
Value & operator &= ( Value &lhs, const Value &rhs );
[[nodiscard]] Value operator | ( const Value &lhs, const Value &rhs );
Value & operator |= ( Value &lhs, const Value &rhs );
[[nodiscard]] Value operator ^ ( const Value &lhs, const Value &rhs );
Value & operator ^= ( Value &lhs, const Value &rhs );
[[nodiscard]] Value operator % ( const Value &lhs, const Value &rhs );
Value & operator %= ( Value &lhs, const Value &rhs );

enum ToIntResult
{
	Success,
	Failed,
	Overflow,
	Underflow,
};

[[nodiscard]] ToIntResult to_int( i32 *value, char const *str, char **endOut = nullptr, i32 base = 0 );
[[nodiscard]] ToIntResult to_int( u32 *value, char const *str, char **endOut = nullptr, i32 base = 0 );
[[nodiscard]] ToIntResult to_int( i64 *value, char const *str, char **endOut = nullptr, i32 base = 0 );
[[nodiscard]] ToIntResult to_int( u64 *value, char const *str, char **endOut = nullptr, i32 base = 0 );

[[nodiscard]] ToIntResult parse_integer_literal( i32 *value, char const *str, char **endOut = nullptr );
[[nodiscard]] ToIntResult parse_integer_literal( i64 *value, char const *str, char **endOut = nullptr );

// --------------------------------------------------------------------

template <>
struct std::formatter<ValueType>
{
	constexpr auto parse( std::format_parse_context &ctx )
	{
		return ctx.begin();
	}

	std::format_context::iterator format( const ValueType &valueType, std::format_context &ctx ) const
	{
		const char *name = "Unknown ValueType";

		switch ( valueType )
		{
		case ValueType::Undefined: name = "Undefined"; break;
		case ValueType::NumberI32: name = "NumberI32"; break;
		case ValueType::NumberI64: name = "NumberI64"; break;
		case ValueType::NumberF64: name = "NumberF64"; break;
		case ValueType::StringLiteral: name = "StringLiteral"; break;
		case ValueType::Struct: name = "Struct"; break;
		case ValueType::Arr: name = "Array"; break;
		case ValueType::TokenID: name = "TokenID"; break;
		case ValueType::KeywordID: name = "KeywordID"; break;
		case ValueType::Node: name = "Node"; break;
		case ValueType::InbuiltFunc: name = "InbuiltFunc"; break;
		case ValueType::Reference: name = "Reference"; break;
		case ValueType::File: name = "File"; break;
		case ValueType::Command: name = "Command"; break;
		case ValueType::DirectoryEntry: name = "DirectoryEntry"; break;
		case ValueType::Binary: name = "Binary"; break;
		default: name = "Unhandled ValueType"; break;
		}

		return std::format_to( ctx.out(), "{}", name );
	}
};

template <>
struct std::formatter<Value> : std::formatter<string_view>
{
	constexpr auto parse( std::format_parse_context &ctx )
	{
		return ctx.begin();
	}

	std::format_context::iterator format( const Value &value, std::format_context &ctx ) const
	{
		switch ( value.type )
		{
		case ValueType::Undefined:			return std::format_to( ctx.out(), "Undefined" );
		case ValueType::NumberI32:			return std::format_to( ctx.out(), "{}", value.valueI32 );
		case ValueType::NumberI64:			return std::format_to( ctx.out(), "{}", value.valueI64 );
		case ValueType::NumberF64:			return std::format_to( ctx.out(), "{}", value.valueF64 );
		case ValueType::StringLiteral:		return std::format_to( ctx.out(), "{}", value.valueString );

		case ValueType::Struct:
			{
				std::string temp;
				temp.reserve( value.arr.size() * 64 );
				std::format_to( std::back_inserter( temp ), "{{ " );
				if ( !value.map.empty() )
				{
					auto entry = []( std::string &temp, auto iter, bool &f )
					{
						if ( iter->first.name != "parent" )
						{
							if ( f )
								std::format_to( std::back_inserter( temp ), "{}:{}", iter->first.name, iter->second );
							else
								std::format_to( std::back_inserter( temp ), ", {}:{}", iter->first.name, iter->second );
							f = false;
						}
					};

					bool first = true;
					auto iter = value.map.begin();
					entry( temp, iter, first );
					for ( ++iter; iter != value.map.end(); ++iter )
						entry( temp, iter, first );
				}
				std::format_to( std::back_inserter( temp ), " }}" );
				return std::formatter<string_view>::format( temp, ctx );
			}
			break;

		case ValueType::Arr:
			{
				std::string temp;
				temp.reserve( value.arr.size() * 32 );
				std::format_to( std::back_inserter( temp ), "[ " );

				if ( !value.arr.empty() )
				{
					std::format_to( std::back_inserter( temp ), "{}", value.arr[ 0 ] );
					for ( u64 i = 1, count = value.arr.size(); i < count; ++i )
						std::format_to( std::back_inserter( temp ), ", {}", value.arr[ i ] );
				}

				std::format_to( std::back_inserter( temp ), "]({})", value.arr.size() );

				return std::formatter<string_view>::format( temp, ctx );
			}
			break;

		case ValueType::TokenID:			return std::format_to( ctx.out(), "{}", value.valueString );
		case ValueType::KeywordID:			return std::format_to( ctx.out(), "{}", value.valueString );
		case ValueType::Node:				return std::format_to( ctx.out(), "Function" );
		case ValueType::InbuiltFunc:		return std::format_to( ctx.out(), "InbuiltFunc" );
		case ValueType::Reference:			return std::format_to( ctx.out(), "{}", *value.valueRef );
		case ValueType::File:				return std::format_to( ctx.out(), "{}", value.valueString );
		case ValueType::Command:			return std::format_to( ctx.out(), "{}", Keywords[ static_cast<i32>( value.keywordID ) ].name );
		case ValueType::DirectoryEntry:		return std::format_to( ctx.out(), "{}", value.valueString );
		case ValueType::Binary:				return std::format_to( ctx.out(), "Binary({})", value.binary.size() );
		}

		return std::format_to( ctx.out(), "Unhandled value ValueType( {} )", value.type );
	}
};