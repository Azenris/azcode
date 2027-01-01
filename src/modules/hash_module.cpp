
#include <string>
#include <vector>

#include "hash_digest.h"
#include "hash_module.h"
#include "interpreter.h"

namespace
{
	struct HashCRC32Table
	{
		u32 data[ 256 ];
	};

	constexpr HashCRC32Table HASH_CRC32_TABLE = []()
	{
		HashCRC32Table table;

		for ( u32 i = 0; i < 256; ++i )
		{
			u32 c = i;

			for ( i32 j = 0; j < 8; ++j )
			{
				if ( c & 1 )
					c = ( c >> 1 ) ^ 0xEDB88320;
				else
					c >>= 1;
			}

			table.data[ i ] = c;
		}

		return table;
	}();

	[[nodiscard]] u32 hash_crc32_bytes( const u8 *data, u64 size )
	{
		u32 crc = 0xffffffff;

		for ( u64 i = 0; i < size; ++i )
			crc = HASH_CRC32_TABLE.data[ ( crc ^ data[ i ] ) & 0xFF ] ^ ( crc >> 8 );

		return crc ^ 0xffffffff;
	}

	[[nodiscard]] u64 hash_fnv_1a( u64 a, u64 b, u64 c )
	{
		constexpr u64 primeMultiplier = 0x100000001b3;
		u64 hash = 0xcbf29ce484222325;
		hash ^= a;
		hash *= primeMultiplier;
		hash ^= b;
		hash *= primeMultiplier;
		hash ^= c;
		hash *= primeMultiplier;
		return hash;
	}

	[[nodiscard]] u32 hash_murmur( u64 a, u64 b )
	{
		constexpr u64 m = 0xc6a4a7935bd1e995;
		constexpr i32 r = 47;
		a ^= b;
		a *= m;
		a ^= a >> r;
		b *= m;
		b ^= b >> r;
		return static_cast<u32>( a ^ b );
	}

	[[nodiscard]] Value hash_arg_value( Interpreter *interpreter, Node *arg )
	{
		Value value = interpreter->run( arg );
		return value.deref();
	}

	template <typename Digest>
	Value hash_digest_builtin( Interpreter *interpreter, Node *args, const char *name, Digest ( *digest )( const u8 *, u64 ) )
	{
		if ( args->children.empty() || args->children.size() > 2 )
			interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "{} received incorrect arguments. Got {} expected 1 or 2.", name, args->children.size() );

		Arg arg = &args->children[ 0 ];
		Node *dataNode = arg.next();
		ValueBytes data( interpreter->run( dataNode ) );

		if ( !value_read_bytes( interpreter, dataNode, data ) )
			interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "{} expects a string, an array of byte values, binary data, or a file.", name );

		u64 size = data.size;

		if ( args->children.size() == 2 )
		{
			Node *sizeNode = arg;
			Value sizeValue = hash_arg_value( interpreter, sizeNode );
			i64 requestedSize = sizeValue.get_as_i64( interpreter, sizeNode );
			size = requestedSize > 0 ? static_cast<u64>( requestedSize ) : 0;
			if ( size > data.size )
				size = data.size;
		}

		Digest digestBytes = digest( data.data, size );
		constexpr const char hex[] = "0123456789abcdef";
		std::string hexString;
		hexString.reserve( digestBytes.size() * 2 );

		for ( u8 byte : digestBytes )
		{
			hexString.push_back( hex[ ( byte >> 4 ) & 0xF ] );
			hexString.push_back( hex[ byte & 0xF ] );
		}

		return Value( hexString );
	}
}

Value BuiltInNode_Struct_HASH_CRC32( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	if ( args->children.empty() || args->children.size() > 2 )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "crc32 received incorrect arguments. Got {} expected 1 or 2.", args->children.size() );

	Arg arg = &args->children[ 0 ];
	Node *dataNode = arg.next();
	ValueBytes data( interpreter->run( dataNode ) );

	if ( !value_read_bytes( interpreter, dataNode, data ) )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "crc32 expects a string, an array of byte values, binary data, or a file." );

	u64 size = data.size;

	if ( args->children.size() == 2 )
	{
		Node *sizeNode = arg;
		Value sizeValue = hash_arg_value( interpreter, sizeNode );
		i64 requestedSize = sizeValue.get_as_i64( interpreter, sizeNode );
		size = requestedSize > 0 ? static_cast<u64>( requestedSize ) : 0;
		if ( size > data.size )
			size = data.size;
	}

	return static_cast<i64>( hash_crc32_bytes( data.data, size ) );
}

Value BuiltInNode_Struct_HASH_FNV1a( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "fnv_1a", args, 3 );
	Arg arg = &args->children[ 0 ];
	Node *aNode = arg.next();
	Node *bNode = arg.next();
	Node *cNode = arg;
	Value aValue = hash_arg_value( interpreter, aNode );
	Value bValue = hash_arg_value( interpreter, bNode );
	Value cValue = hash_arg_value( interpreter, cNode );
	u64 a = static_cast<u64>( aValue.get_as_i64( interpreter, aNode ) );
	u64 b = static_cast<u64>( bValue.get_as_i64( interpreter, bNode ) );
	u64 c = static_cast<u64>( cValue.get_as_i64( interpreter, cNode ) );
	return static_cast<i64>( hash_fnv_1a( a, b, c ) );
}

Value BuiltInNode_Struct_HASH_Murmur( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "murmur", args, 2 );
	Arg arg = &args->children[ 0 ];
	Node *aNode = arg.next();
	Node *bNode = arg;
	Value aValue = hash_arg_value( interpreter, aNode );
	Value bValue = hash_arg_value( interpreter, bNode );
	u64 a = static_cast<u64>( aValue.get_as_i64( interpreter, aNode ) );
	u64 b = static_cast<u64>( bValue.get_as_i64( interpreter, bNode ) );
	return static_cast<i64>( hash_murmur( a, b ) );
}

Value BuiltInNode_Struct_HASH_SHA1( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	return hash_digest_builtin( interpreter, args, "sha1", hash_digest::sha1 );
}

Value BuiltInNode_Struct_HASH_SHA224( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	return hash_digest_builtin( interpreter, args, "sha224", hash_digest::sha224 );
}

Value BuiltInNode_Struct_HASH_SHA256( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	return hash_digest_builtin( interpreter, args, "sha256", hash_digest::sha256 );
}

Value BuiltInNode_Struct_HASH_SHA384( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	return hash_digest_builtin( interpreter, args, "sha384", hash_digest::sha384 );
}

Value BuiltInNode_Struct_HASH_SHA512( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	return hash_digest_builtin( interpreter, args, "sha512", hash_digest::sha512 );
}

Value BuiltInNode_Struct_HASH_RIPEMD160( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	return hash_digest_builtin( interpreter, args, "ripemd160", hash_digest::ripemd160 );
}
