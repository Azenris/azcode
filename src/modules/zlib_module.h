
#pragma once

#include "types.h"
#include "value.h"

struct Interpreter;
struct Node;

namespace zlib
{
	enum ZLIB_RESULT
	{
		ZLIB_OK,
		ZLIB_STREAM_END,
		ZLIB_NEED_DICT,
		ZLIB_STREAM_ERROR,
		ZLIB_DATA_ERROR,
		ZLIB_MEM_ERROR,
		ZLIB_BUF_ERROR,
		ZLIB_VERSION_ERROR,
		ZLIB_INPUT_ERROR,
		ZLIB_UNKNOWN,
	};

	i32 compress( u8 *dest, u64 *destSize, const u8 *source, u64 sourceSize, const char **error = nullptr );
	i32 uncompress( u8 *dest, u64 *destSize, const u8 *source, u64 sourceSize, const char **error = nullptr );
	[[nodiscard]] u32 compress_bound( u64 size );
}

Value BuiltInNode_Struct_ZLIB_Compress( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_ZLIB_Uncompress( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_ZLIB_CompressBound( Interpreter *interpreter, Value &self, Node *args );
