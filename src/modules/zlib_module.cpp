
#include <algorithm>
#include <string>
#include <vector>

#include <zlib.h>

#include "zlib_module.h"
#include "interpreter.h"

namespace zlib
{
	i32 compress( u8 *dest, u64 *destSize, const u8 *source, u64 sourceSize, const char **error )
	{
		if ( !dest )
		{
			if ( error )
				*error = "zlib::compress : [dest is nullptr]";
			return ZLIB_INPUT_ERROR;
		}

		if ( !destSize )
		{
			if ( error )
				*error = "zlib::compress : [destSize is nullptr]";
			return ZLIB_INPUT_ERROR;
		}

		if ( !source )
		{
			if ( error )
				*error = "zlib::compress : [source is nullptr]";
			return ZLIB_INPUT_ERROR;
		}

		if ( !sourceSize )
		{
			if ( error )
				*error = "zlib::compress : [sourceSize is 0]";
			return ZLIB_INPUT_ERROR;
		}

		uLongf _destSize = static_cast<uLong>( *destSize );

		i32 result = ::compress( dest, &_destSize, source, static_cast<uLong>( sourceSize ) );

		*destSize = _destSize;

		switch ( result )
		{
		case Z_OK:             if ( error ) *error = ""; result = ZLIB_OK;           break;
		case Z_STREAM_END:     if ( error ) *error = ""; result = ZLIB_STREAM_END;   break;
		case Z_NEED_DICT:      if ( error ) *error = ""; result = ZLIB_NEED_DICT;    break;

			// errors
		case Z_STREAM_ERROR:   if ( error ) *error = "zlib::compress : [ stream error]"; result = ZLIB_STREAM_ERROR;     break;
		case Z_DATA_ERROR:     if ( error ) *error = "zlib::compress : [   data error]"; result = ZLIB_DATA_ERROR;       break;
		case Z_MEM_ERROR:      if ( error ) *error = "zlib::compress : [ memory error]"; result = ZLIB_MEM_ERROR;        break;
		case Z_BUF_ERROR:      if ( error ) *error = "zlib::compress : [ buffer error]"; result = ZLIB_BUF_ERROR;        break;
		case Z_VERSION_ERROR:  if ( error ) *error = "zlib::compress : [version error]"; result = ZLIB_VERSION_ERROR;    break;
		default:               if ( error ) *error = "zlib::compress : [unknown error]"; result = ZLIB_UNKNOWN;          break;
		}

		return result;
	}

	i32 uncompress( u8 *dest, u64 *destSize, const u8 *source, u64 sourceSize, const char **error )
	{
		if ( !dest )
		{
			if ( error )
				*error = "zlib::uncompress : [dest is nullptr]";
			return ZLIB_INPUT_ERROR;
		}

		if ( !destSize )
		{
			if ( error )
				*error = "zlib::uncompress : [destSize is nullptr]";
			return ZLIB_INPUT_ERROR;
		}

		if ( !source )
		{
			if ( error )
				*error = "zlib::uncompress : [source is nullptr]";
			return ZLIB_INPUT_ERROR;
		}

		if ( !sourceSize )
		{
			if ( error )
				*error = "zlib::uncompress : [sourceSize is 0]";
			return ZLIB_INPUT_ERROR;
		}

		uLongf _destSize = static_cast<uLong>( *destSize );

		i32 result = ::uncompress( dest, &_destSize, source, static_cast<uLong>( sourceSize ) );

		*destSize = _destSize;

		switch ( result )
		{
		case Z_OK:             if ( error ) *error = ""; result = ZLIB_OK;           break;
		case Z_STREAM_END:     if ( error ) *error = ""; result = ZLIB_STREAM_END;   break;
		case Z_NEED_DICT:      if ( error ) *error = ""; result = ZLIB_NEED_DICT;    break;

			// errors
		case Z_STREAM_ERROR:   if ( error ) *error = "zlib::uncompress : [ stream error]"; result = ZLIB_STREAM_ERROR;   break;
		case Z_DATA_ERROR:     if ( error ) *error = "zlib::uncompress : [   data error]"; result = ZLIB_DATA_ERROR;     break;
		case Z_MEM_ERROR:      if ( error ) *error = "zlib::uncompress : [ memory error]"; result = ZLIB_MEM_ERROR;      break;
		case Z_BUF_ERROR:      if ( error ) *error = "zlib::uncompress : [ buffer error]"; result = ZLIB_BUF_ERROR;      break;
		case Z_VERSION_ERROR:  if ( error ) *error = "zlib::uncompress : [version error]"; result = ZLIB_VERSION_ERROR;  break;
		default:               if ( error ) *error = "zlib::uncompress : [unknown error]"; result = ZLIB_UNKNOWN;        break;
		}

		return result;
	}

	[[nodiscard]] u32 compress_bound( u64 size )
	{
		return static_cast<u32>( ::compressBound( static_cast<uLong>( size ) ) );
	}
}

namespace
{
	[[nodiscard]] Value zlib_arg_value( Interpreter *interpreter, Node *arg )
	{
		Value value = interpreter->run( arg );
		return value.deref();
	}

	[[nodiscard]] u64 zlib_resolve_size( Interpreter *interpreter, Node *node, u64 available )
	{
		Value sizeValue = zlib_arg_value( interpreter, node );
		i64 requestedSize = sizeValue.get_as_i64( interpreter, node );
		if ( requestedSize <= 0 )
			return 0;
		const u64 size = static_cast<u64>( requestedSize );
		return size > available ? available : size;
	}

	[[nodiscard]] std::vector<u8> zlib_compress_bytes( const u8 *source, u64 sourceSize, Interpreter *interpreter, Node *args )
	{
		if ( sourceSize == 0 )
		{
			uLongf destSize = ::compressBound( 0 );
			std::vector<u8> dest( static_cast<std::size_t>( destSize ) );
			const u8 dummy = 0;
			i32 result = ::compress( reinterpret_cast<Bytef *>( dest.data() ), &destSize, &dummy, 0 );
			if ( result != Z_OK )
				interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "compress failed with zlib error {}.", result );
			dest.resize( static_cast<std::size_t>( destSize ) );
			return dest;
		}

		const u64 bound = ::zlib::compress_bound( sourceSize );
		if ( bound == 0 )
			interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "compress failed: input is too large." );

		std::vector<u8> dest( static_cast<std::size_t>( bound ) );
		u64 destSize = bound;
		const char *error = nullptr;
		i32 result = ::zlib::compress(
			dest.data(),
			&destSize,
			source,
			sourceSize,
			&error );

		if ( result != ::zlib::ZLIB_OK )
			interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "{}", error && *error ? error : "compress failed." );

		dest.resize( static_cast<std::size_t>( destSize ) );
		return dest;
	}

	[[nodiscard]] std::vector<u8> zlib_uncompress_bytes( const u8 *source, u64 sourceSize, u64 initialCapacity, Interpreter *interpreter, Node *args )
	{
		if ( !source || sourceSize == 0 )
			return std::vector<u8>();

		constexpr u64 MaxCapacity = 1ull << 31;
		u64 capacity = initialCapacity > 0 ? initialCapacity : std::max<u64>( sourceSize * 4, 64 );

		for ( ;; )
		{
			if ( capacity > MaxCapacity )
				interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "uncompress failed: output is too large." );

			std::vector<u8> dest( static_cast<std::size_t>( capacity ) );
			u64 destSize = capacity;
			const char *error = nullptr;
			i32 result = ::zlib::uncompress(
				dest.data(),
				&destSize,
				source,
				sourceSize,
				&error );

			if ( result == ::zlib::ZLIB_OK )
			{
				dest.resize( static_cast<std::size_t>( destSize ) );
				return dest;
			}

			if ( result == ::zlib::ZLIB_BUF_ERROR )
			{
				if ( capacity >= MaxCapacity )
					interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "uncompress failed: output is too large." );
				capacity *= 2;
				continue;
			}

			interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "{}", error && *error ? error : "uncompress failed." );
		}
	}
}

Value BuiltInNode_Struct_ZLIB_Compress( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;

	if ( args->children.empty() || args->children.size() > 2 )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "compress received incorrect arguments. Got {} expected 1 or 2.", args->children.size() );

	Arg arg = &args->children[ 0 ];
	Node *dataNode = arg.next();
	ValueBytes source( interpreter->run( dataNode ) );

	if ( !value_read_bytes( interpreter, dataNode, source ) )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "compress expects a string, an array of byte values, binary data, or a file." );

	u64 sourceSize = source.size;
	if ( args->children.size() == 2 )
		sourceSize = zlib_resolve_size( interpreter, arg, sourceSize );

	return Value( zlib_compress_bytes( source.data, sourceSize, interpreter, args ) );
}

Value BuiltInNode_Struct_ZLIB_Uncompress( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;

	if ( args->children.empty() || args->children.size() > 2 )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "uncompress received incorrect arguments. Got {} expected 1 or 2.", args->children.size() );

	Arg arg = &args->children[ 0 ];
	Node *dataNode = arg.next();
	ValueBytes source( interpreter->run( dataNode ) );

	if ( !value_read_bytes( interpreter, dataNode, source ) )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "uncompress expects a string, an array of byte values, binary data, or a file." );

	u64 initialCapacity = 0;
	if ( args->children.size() == 2 )
	{
		Value sizeValue = zlib_arg_value( interpreter, arg );
		i64 requestedSize = sizeValue.get_as_i64( interpreter, arg );
		if ( requestedSize > 0 )
			initialCapacity = static_cast<u64>( requestedSize );
	}

	return Value( zlib_uncompress_bytes( source.data, source.size, initialCapacity, interpreter, args ) );
}

Value BuiltInNode_Struct_ZLIB_CompressBound( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "compress_bound", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value sizeValue = zlib_arg_value( interpreter, arg );
	i64 size = sizeValue.get_as_i64( interpreter, arg );
	if ( size < 0 )
		return static_cast<i64>( 0 );
	return static_cast<i64>( ::zlib::compress_bound( static_cast<u64>( size ) ) );
}
