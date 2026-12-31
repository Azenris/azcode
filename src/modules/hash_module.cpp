
#include <string>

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
}

Value BuiltInNode_Struct_HASH_CRC32( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	if ( args->children.empty() || args->children.size() > 2 )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "crc32 received incorrect arguments. Got {} expected 1 or 2.", args->children.size() );

	Arg arg = &args->children[ 0 ];
	Node *dataNode = arg.next();
	Value dataValue = hash_arg_value( interpreter, dataNode );
	u64 size = 0;

	if ( args->children.size() == 2 )
	{
		Node *sizeNode = arg;
		Value sizeValue = hash_arg_value( interpreter, sizeNode );
		i64 requestedSize = sizeValue.get_as_i64( interpreter, sizeNode );
		size = requestedSize > 0 ? static_cast<u64>( requestedSize ) : 0;
	}

	if ( dataValue.type == ValueType::StringLiteral )
	{
		if ( args->children.size() == 1 || size > dataValue.valueString.size() )
			size = dataValue.valueString.size();
		return static_cast<i64>( hash_crc32_bytes( reinterpret_cast<const u8 *>( dataValue.valueString.data() ), size ) );
	}

	if ( dataValue.type == ValueType::Arr )
	{
		if ( args->children.size() == 1 || size > dataValue.arr.size() )
			size = dataValue.arr.size();

		std::string bytes;
		bytes.reserve( static_cast<std::size_t>( size ) );
		for ( u64 i = 0; i < size; ++i )
		{
			Value &entry = dataValue.arr[ i ].deref();
			bytes.push_back( static_cast<char>( static_cast<u8>( entry.get_as_i64( interpreter, dataNode ) & 0xff ) ) );
		}
		return static_cast<i64>( hash_crc32_bytes( reinterpret_cast<const u8 *>( bytes.data() ), bytes.size() ) );
	}

	interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "crc32 expects a string or an array of byte values." );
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
