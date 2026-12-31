
#include <string>

#include "base64_module.h"
#include "interpreter.h"

namespace
{
	constexpr const char *BASE64_TO_CHARS =
		"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
		"abcdefghijklmnopqrstuvwxyz"
		"0123456789+/";

	constexpr u8 BASE64_FROM_CHARS[] =
	{
		255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
		255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
		255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,  62, 255,  62, 255,  63,
		 52,  53,  54,  55,  56,  57,  58,  59,  60,  61, 255, 255,   0, 255, 255, 255,
		255,   0,   1,   2,   3,   4,   5,   6,   7,   8,   9,  10,  11,  12,  13,  14,
		 15,  16,  17,  18,  19,  20,  21,  22,  23,  24,  25, 255, 255, 255, 255,  63,
		255,  26,  27,  28,  29,  30,  31,  32,  33,  34,  35,  36,  37,  38,  39,  40,
		 41,  42,  43,  44,  45,  46,  47,  48,  49,  50,  51, 255, 255, 255, 255, 255
	};

	[[nodiscard]] u64 base64_encode_bound_value( u64 size )
	{
		u64 reqSize = size;
		while ( ( reqSize % 3 ) != 0 )
			reqSize += 1;
		return 4 * reqSize / 3;
	}

	// Returns true on success. For an empty source the encoded output is empty.
	[[nodiscard]] bool base64_encode_bytes( const u8 *source, u64 sourceSize, std::string &out, const char **error )
	{
		if ( !source )
		{
			if ( error )
				*error = "base64::encode : [source is nullptr]";
			return false;
		}

		out.clear();
		out.reserve( static_cast<std::size_t>( base64_encode_bound_value( sourceSize ) ) );

		for ( u64 i = 0; i < sourceSize; i += 3 )
		{
			const u64 remaining = sourceSize - i;
			const u8 byte0 = source[ i ];
			const u8 byte1 = remaining > 1 ? source[ i + 1 ] : 0;
			const u8 byte2 = remaining > 2 ? source[ i + 2 ] : 0;

			out.push_back( BASE64_TO_CHARS[ ( byte0 & 0xfc ) >> 2 ] );
			out.push_back( BASE64_TO_CHARS[ ( ( byte0 & 0x03 ) << 4 ) + ( ( byte1 & 0xf0 ) >> 4 ) ] );
			out.push_back( remaining > 1 ? BASE64_TO_CHARS[ ( ( byte1 & 0x0f ) << 2 ) + ( ( byte2 & 0xc0 ) >> 6 ) ] : '=' );
			out.push_back( remaining > 2 ? BASE64_TO_CHARS[ byte2 & 0x3f ] : '=' );
		}

		return true;
	}

	[[nodiscard]] bool base64_decode_bytes( const u8 *source, u64 sourceSize, std::string &out, const char **error )
	{
		if ( !source )
		{
			if ( error )
				*error = "base64::decode : [source is nullptr]";
			return false;
		}

		if ( sourceSize % 4 != 0 )
		{
			if ( error )
				*error = "base64::decode : [sourceSize is not divisble by 4]";
			return false;
		}

		out.clear();
		out.reserve( static_cast<std::size_t>( ( 3 * sourceSize ) / 4 ) );

		for ( u64 i = 0; i < sourceSize; i += 4 )
		{
			const u8 byte0 = ( source[ i + 0 ] <= 'z' ) ? BASE64_FROM_CHARS[ source[ i + 0 ] ] : 0xff;
			const u8 byte1 = ( source[ i + 1 ] <= 'z' ) ? BASE64_FROM_CHARS[ source[ i + 1 ] ] : 0xff;
			const u8 byte2 = ( source[ i + 2 ] <= 'z' ) ? BASE64_FROM_CHARS[ source[ i + 2 ] ] : 0xff;
			const u8 byte3 = ( source[ i + 3 ] <= 'z' ) ? BASE64_FROM_CHARS[ source[ i + 3 ] ] : 0xff;

			if ( byte1 != 0xff )
				out.push_back( static_cast<char>( ( ( byte0 & 0x3f ) << 2 ) + ( ( byte1 & 0x30 ) >> 4 ) ) );

			if ( byte2 != 0xff )
				out.push_back( static_cast<char>( ( ( byte1 & 0x0f ) << 4 ) + ( ( byte2 & 0x3c ) >> 2 ) ) );

			if ( byte3 != 0xff )
				out.push_back( static_cast<char>( ( ( byte2 & 0x03 ) << 6 ) + ( ( byte3 & 0x3f ) >> 0 ) ) );
		}

		return true;
	}

	[[nodiscard]] Value base64_arg_value( Interpreter *interpreter, Node *arg )
	{
		Value value = interpreter->run( arg );
		return value.deref();
	}

	[[nodiscard]] bool base64_read_source( Interpreter *interpreter, Node *node, std::string &out )
	{
		Value value = base64_arg_value( interpreter, node );
		Value &source = value.deref();

		if ( source.type == ValueType::StringLiteral )
		{
			out = source.valueString;
			return true;
		}

		if ( source.type == ValueType::Arr )
		{
			out.clear();
			out.reserve( source.arr.size() );
			for ( Value &entry : source.arr )
			{
				Value &byteValue = entry.deref();
				out.push_back( static_cast<char>( static_cast<u8>( byteValue.get_as_i64( interpreter, node ) & 0xff ) ) );
			}
			return true;
		}

		return false;
	}

	[[nodiscard]] u64 base64_resolve_size( Interpreter *interpreter, Node *node, u64 available )
	{
		Value sizeValue = base64_arg_value( interpreter, node );
		i64 requestedSize = sizeValue.get_as_i64( interpreter, node );
		if ( requestedSize <= 0 )
			return 0;
		const u64 size = static_cast<u64>( requestedSize );
		return size > available ? available : size;
	}
}

Value BuiltInNode_Struct_BASE64_Encode( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;

	if ( args->children.empty() || args->children.size() > 2 )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "encode received incorrect arguments. Got {} expected 1 or 2.", args->children.size() );

	Arg arg = &args->children[ 0 ];
	Node *dataNode = arg.next();
	std::string source;

	if ( !base64_read_source( interpreter, dataNode, source ) )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "encode expects a string or an array of byte values." );

	u64 sourceSize = source.size();
	if ( args->children.size() == 2 )
		sourceSize = base64_resolve_size( interpreter, arg, sourceSize );

	if ( sourceSize == 0 )
		return std::string();

	std::string encoded;
	const char *error = nullptr;
	if ( !base64_encode_bytes( reinterpret_cast<const u8 *>( source.data() ), sourceSize, encoded, &error ) )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "{}", error ? error : "base64::encode failed." );

	return encoded;
}

Value BuiltInNode_Struct_BASE64_Decode( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;

	if ( args->children.empty() || args->children.size() > 2 )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "decode received incorrect arguments. Got {} expected 1 or 2.", args->children.size() );

	Arg arg = &args->children[ 0 ];
	Node *dataNode = arg.next();
	std::string source;

	if ( !base64_read_source( interpreter, dataNode, source ) )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "decode expects a string or an array of byte values." );

	u64 sourceSize = source.size();
	if ( args->children.size() == 2 )
		sourceSize = base64_resolve_size( interpreter, arg, sourceSize );

	if ( sourceSize == 0 )
		return std::string();

	std::string decoded;
	const char *error = nullptr;
	if ( !base64_decode_bytes( reinterpret_cast<const u8 *>( source.data() ), sourceSize, decoded, &error ) )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "{}", error ? error : "base64::decode failed." );

	return decoded;
}

Value BuiltInNode_Struct_BASE64_EncodeBound( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "encode_bound", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value sizeValue = base64_arg_value( interpreter, arg );
	i64 size = sizeValue.get_as_i64( interpreter, arg );
	if ( size <= 0 )
		return static_cast<i64>( 0 );
	return static_cast<i64>( base64_encode_bound_value( static_cast<u64>( size ) ) );
}
