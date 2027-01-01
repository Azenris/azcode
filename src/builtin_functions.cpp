
#include <algorithm>
#include <string>
#include <unordered_map>

#include "builtin_functions.h"
#include "interpreter.h"
#include "modules/os_module.h"
#include "modules/net_module.h"
#include "modules/math_module.h"
#include "modules/hash_module.h"
#include "modules/base64_module.h"
#include "modules/zlib_module.h"
#include "modules/random_module.h"
#include "modules/ease_module.h"
#include "modules/reflect_module.h"

static Value BuiltInNode_Count( Interpreter *interpreter, Value &self, Node *args )
{
	interpreter->expect_arg( "count", args, 0 );
	Value &value = self.deref();
	if ( value.type == ValueType::Struct )
		return static_cast<i64>( value.map.size() );
	return static_cast<i64>( value.arr.size() );
}

static Value BuiltInNode_Array_Push( Interpreter *interpreter, Value &self, Node *args )
{
	Value &l = self.deref();
	for ( auto arg : args->children )
		l.arr.push_back( interpreter->run( arg ) );
	return 0;
}

static Value BuiltInNode_Array_Pop( Interpreter *interpreter, Value &self, Node *args )
{
	interpreter->expect_arg( "pop", args, 1 );
	Value &l = self.deref();
	Value ret = l.arr.back();
	l.arr.pop_back();
	return ret;
}

static Value BuiltInNode_Array_Sort( Interpreter *interpreter, Value &self, Node *args )
{
	Value &l = self.deref();

	if ( args->children.empty() )
	{
		std::ranges::sort( l.arr, std::ranges::less() );
	}
	else if ( interpreter->run( args->children[ 0 ] ).get_as_bool( interpreter, args ) )
	{
		std::ranges::sort( l.arr, std::ranges::less() );
	}
	else
	{
		std::ranges::sort( l.arr, std::ranges::greater() );
	}

	return 0;
}

static Value BuiltInNode_Array_Tally( Interpreter *interpreter, Value &self, Node *args )
{
	interpreter->expect_arg( "tally", args, 0 );
	Value &l = self.deref();
	i64 total = 0;
	f64 floatTotal = 0.0;
	bool hasFloat = false;

	for ( Value &element : l.arr )
	{
		const Value &value = element.deref();
		if ( value.type == ValueType::NumberI32 )
		{
			total += value.valueI32;
			floatTotal += value.valueI32;
		}
		else if ( value.type == ValueType::NumberI64 )
		{
			total += value.valueI64;
			floatTotal += static_cast<f64>( value.valueI64 );
		}
		else if ( value.type == ValueType::NumberF64 )
		{
			hasFloat = true;
			floatTotal += value.valueF64;
		}
	}

	if ( hasFloat )
		return floatTotal;
	return total;
}

const BuiltinFunction BUILTIN_FUNCTIONS[] =
{
	{ .name = "count", .func = BuiltInNode_Count, .returnUse = ReturnUse::MustUse },
	{ .name = "push", .func = BuiltInNode_Array_Push, .returnUse = ReturnUse::Optional },
	{ .name = "pop", .func = BuiltInNode_Array_Pop, .returnUse = ReturnUse::Optional },
	{ .name = "sort", .func = BuiltInNode_Array_Sort, .returnUse = ReturnUse::Optional },
	{ .name = "tally", .func = BuiltInNode_Array_Tally, .returnUse = ReturnUse::MustUse },
	{ .name = "mkdir", .func = BuiltInNode_Struct_OS_MkDir, .returnUse = ReturnUse::Optional },
	{ .name = "rm", .func = BuiltInNode_Struct_OS_Rm, .returnUse = ReturnUse::Optional },
	{ .name = "open", .func = BuiltInNode_Struct_OS_Open, .returnUse = ReturnUse::MustAssign },
	{ .name = "close", .func = BuiltInNode_Struct_OS_Close, .returnUse = ReturnUse::Optional },
	{ .name = "exists", .func = BuiltInNode_Struct_OS_Exists, .returnUse = ReturnUse::MustUse },
	{ .name = "file_size", .func = BuiltInNode_Struct_OS_FileSize, .returnUse = ReturnUse::MustUse },
	{ .name = "read", .func = BuiltInNode_Struct_OS_Read, .returnUse = ReturnUse::Optional },
	{ .name = "read_line", .func = BuiltInNode_Struct_OS_ReadLine, .returnUse = ReturnUse::Optional },
	{ .name = "read_file", .func = BuiltInNode_Struct_OS_ReadFile, .returnUse = ReturnUse::MustUse },
	{ .name = "write", .func = BuiltInNode_Struct_OS_Write, .returnUse = ReturnUse::Optional },
	{ .name = "write_line", .func = BuiltInNode_Struct_OS_WriteLine, .returnUse = ReturnUse::Optional },
	{ .name = "get_time", .func = BuiltInNode_Struct_OS_GetTime, .returnUse = ReturnUse::MustUse },
	{ .name = "get_date", .func = BuiltInNode_Struct_OS_GetDate, .returnUse = ReturnUse::MustUse },
	{ .name = "list", .func = BuiltInNode_Struct_OS_List, .returnUse = ReturnUse::MustUse },
	{ .name = "entry_type", .func = BuiltInNode_Struct_OS_EntryType, .returnUse = ReturnUse::MustUse },
	{ .name = "structure", .func = BuiltInNode_Struct_OS_Structure, .returnUse = ReturnUse::MustUse },
	{ .name = "init", .func = BuiltInNode_Struct_NET_Init, .returnUse = ReturnUse::Optional },
	{ .name = "quit", .func = BuiltInNode_Struct_NET_Quit, .returnUse = ReturnUse::Optional },
	{ .name = "sockopen", .func = BuiltInNode_Struct_NET_SockOpen, .returnUse = ReturnUse::MustAssign },
	{ .name = "sockvalid", .func = BuiltInNode_Struct_NET_SockValid, .returnUse = ReturnUse::MustUse },
	{ .name = "sockclose", .func = BuiltInNode_Struct_NET_SockClose, .returnUse = ReturnUse::Optional },
	{ .name = "socktimeout", .func = BuiltInNode_Struct_NET_SockTimeout, .returnUse = ReturnUse::Optional },
	{ .name = "sockname", .func = BuiltInNode_Struct_NET_SockName, .returnUse = ReturnUse::MustUse },
	{ .name = "bind", .func = BuiltInNode_Struct_NET_Bind, .returnUse = ReturnUse::Optional },
	{ .name = "listen", .func = BuiltInNode_Struct_NET_Listen, .returnUse = ReturnUse::MustAssign },
	{ .name = "connect", .func = BuiltInNode_Struct_NET_Connect, .returnUse = ReturnUse::Optional },
	{ .name = "send", .func = BuiltInNode_Struct_NET_Send, .returnUse = ReturnUse::Optional },
	{ .name = "recv", .func = BuiltInNode_Struct_NET_Recv, .returnUse = ReturnUse::MustUse },
	{ .name = "abs", .func = BuiltInNode_Struct_MATH_Abs, .returnUse = ReturnUse::MustUse },
	{ .name = "ceil", .func = BuiltInNode_Struct_MATH_Ceil, .returnUse = ReturnUse::MustUse },
	{ .name = "floor", .func = BuiltInNode_Struct_MATH_Floor, .returnUse = ReturnUse::MustUse },
	{ .name = "round", .func = BuiltInNode_Struct_MATH_Round, .returnUse = ReturnUse::MustUse },
	{ .name = "trunc", .func = BuiltInNode_Struct_MATH_Trunc, .returnUse = ReturnUse::MustUse },
	{ .name = "frac", .func = BuiltInNode_Struct_MATH_Frac, .returnUse = ReturnUse::MustUse },
	{ .name = "sign", .func = BuiltInNode_Struct_MATH_Sign, .returnUse = ReturnUse::MustUse },
	{ .name = "sqrt", .func = BuiltInNode_Struct_MATH_Sqrt, .returnUse = ReturnUse::MustUse },
	{ .name = "cbrt", .func = BuiltInNode_Struct_MATH_Cbrt, .returnUse = ReturnUse::MustUse },
	{ .name = "exp", .func = BuiltInNode_Struct_MATH_Exp, .returnUse = ReturnUse::MustUse },
	{ .name = "exp2", .func = BuiltInNode_Struct_MATH_Exp2, .returnUse = ReturnUse::MustUse },
	{ .name = "log", .func = BuiltInNode_Struct_MATH_Log, .returnUse = ReturnUse::MustUse },
	{ .name = "log10", .func = BuiltInNode_Struct_MATH_Log10, .returnUse = ReturnUse::MustUse },
	{ .name = "log2", .func = BuiltInNode_Struct_MATH_Log2, .returnUse = ReturnUse::MustUse },
	{ .name = "pow", .func = BuiltInNode_Struct_MATH_Pow, .returnUse = ReturnUse::MustUse },
	{ .name = "sin", .func = BuiltInNode_Struct_MATH_Sin, .returnUse = ReturnUse::MustUse },
	{ .name = "cos", .func = BuiltInNode_Struct_MATH_Cos, .returnUse = ReturnUse::MustUse },
	{ .name = "tan", .func = BuiltInNode_Struct_MATH_Tan, .returnUse = ReturnUse::MustUse },
	{ .name = "asin", .func = BuiltInNode_Struct_MATH_Asin, .returnUse = ReturnUse::MustUse },
	{ .name = "acos", .func = BuiltInNode_Struct_MATH_Acos, .returnUse = ReturnUse::MustUse },
	{ .name = "atan", .func = BuiltInNode_Struct_MATH_Atan, .returnUse = ReturnUse::MustUse },
	{ .name = "atan2", .func = BuiltInNode_Struct_MATH_Atan2, .returnUse = ReturnUse::MustUse },
	{ .name = "sinh", .func = BuiltInNode_Struct_MATH_Sinh, .returnUse = ReturnUse::MustUse },
	{ .name = "cosh", .func = BuiltInNode_Struct_MATH_Cosh, .returnUse = ReturnUse::MustUse },
	{ .name = "tanh", .func = BuiltInNode_Struct_MATH_Tanh, .returnUse = ReturnUse::MustUse },
	{ .name = "hypot", .func = BuiltInNode_Struct_MATH_Hypot, .returnUse = ReturnUse::MustUse },
	{ .name = "min", .func = BuiltInNode_Struct_MATH_Min, .returnUse = ReturnUse::MustUse },
	{ .name = "max", .func = BuiltInNode_Struct_MATH_Max, .returnUse = ReturnUse::MustUse },
	{ .name = "clamp", .func = BuiltInNode_Struct_MATH_Clamp, .returnUse = ReturnUse::MustUse },
	{ .name = "next_power_of_2", .func = BuiltInNode_Struct_MATH_NextPowerOf2, .returnUse = ReturnUse::MustUse },
	{ .name = "is_power_of_2", .func = BuiltInNode_Struct_MATH_IsPowerOf2, .returnUse = ReturnUse::MustUse },
	{ .name = "crc32", .func = BuiltInNode_Struct_HASH_CRC32, .returnUse = ReturnUse::MustUse },
	{ .name = "fnv_1a", .func = BuiltInNode_Struct_HASH_FNV1a, .returnUse = ReturnUse::MustUse },
	{ .name = "murmur", .func = BuiltInNode_Struct_HASH_Murmur, .returnUse = ReturnUse::MustUse },
	{ .name = "encode", .func = BuiltInNode_Struct_BASE64_Encode, .returnUse = ReturnUse::MustUse },
	{ .name = "decode", .func = BuiltInNode_Struct_BASE64_Decode, .returnUse = ReturnUse::MustUse },
	{ .name = "encode_bound", .func = BuiltInNode_Struct_BASE64_EncodeBound, .returnUse = ReturnUse::MustUse },
	{ .name = "compress", .func = BuiltInNode_Struct_ZLIB_Compress, .returnUse = ReturnUse::MustUse },
	{ .name = "uncompress", .func = BuiltInNode_Struct_ZLIB_Uncompress, .returnUse = ReturnUse::MustUse },
	{ .name = "compress_bound", .func = BuiltInNode_Struct_ZLIB_CompressBound, .returnUse = ReturnUse::MustUse },
	{ .name = "set_seed", .func = BuiltInNode_Struct_RANDOM_SetSeed, .returnUse = ReturnUse::Optional },
	{ .name = "get_state", .func = BuiltInNode_Struct_RANDOM_GetState, .returnUse = ReturnUse::MustUse },
	{ .name = "i32", .func = BuiltInNode_Struct_RANDOM_I32, .returnUse = ReturnUse::MustUse },
	{ .name = "i32_range", .func = BuiltInNode_Struct_RANDOM_I32Range, .returnUse = ReturnUse::MustUse },
	{ .name = "i64", .func = BuiltInNode_Struct_RANDOM_I64, .returnUse = ReturnUse::MustUse },
	{ .name = "i64_range", .func = BuiltInNode_Struct_RANDOM_I64Range, .returnUse = ReturnUse::MustUse },
	{ .name = "f32", .func = BuiltInNode_Struct_RANDOM_F32, .returnUse = ReturnUse::MustUse },
	{ .name = "f32_range", .func = BuiltInNode_Struct_RANDOM_F32Range, .returnUse = ReturnUse::MustUse },
	{ .name = "f64", .func = BuiltInNode_Struct_RANDOM_F64, .returnUse = ReturnUse::MustUse },
	{ .name = "f64_range", .func = BuiltInNode_Struct_RANDOM_F64Range, .returnUse = ReturnUse::MustUse },
	{ .name = "iproc", .func = BuiltInNode_Struct_RANDOM_IProc, .returnUse = ReturnUse::MustUse },
	{ .name = "proc", .func = BuiltInNode_Struct_RANDOM_Proc, .returnUse = ReturnUse::MustUse },
	{ .name = "global_count", .func = BuiltInNode_Reflect_GlobalCount, .returnUse = ReturnUse::MustUse },
	{ .name = "local_count", .func = BuiltInNode_Reflect_LocalCount, .returnUse = ReturnUse::MustUse },
	{ .name = "global_names", .func = BuiltInNode_Reflect_GlobalNames, .returnUse = ReturnUse::MustUse },
	{ .name = "local_names", .func = BuiltInNode_Reflect_LocalNames, .returnUse = ReturnUse::MustUse },
	{ .name = "global_variables", .func = BuiltInNode_Reflect_GlobalVariables, .returnUse = ReturnUse::MustUse },
	{ .name = "local_variables", .func = BuiltInNode_Reflect_LocalVariables, .returnUse = ReturnUse::MustUse },
	{ .name = "variable_type", .func = BuiltInNode_Reflect_VariableType, .returnUse = ReturnUse::MustUse },
	{ .name = "delete_global", .func = BuiltInNode_Reflect_DeleteGlobal, .returnUse = ReturnUse::Optional },
	{ .name = "linear", .func = BuiltInNode_Ease_Linear, .returnUse = ReturnUse::MustUse },
	{ .name = "in_quad", .func = BuiltInNode_Ease_InQuad, .returnUse = ReturnUse::MustUse },
	{ .name = "out_quad", .func = BuiltInNode_Ease_OutQuad, .returnUse = ReturnUse::MustUse },
	{ .name = "in_out_quad", .func = BuiltInNode_Ease_InOutQuad, .returnUse = ReturnUse::MustUse },
	{ .name = "in_cubic", .func = BuiltInNode_Ease_InCubic, .returnUse = ReturnUse::MustUse },
	{ .name = "out_cubic", .func = BuiltInNode_Ease_OutCubic, .returnUse = ReturnUse::MustUse },
	{ .name = "in_out_cubic", .func = BuiltInNode_Ease_InOutCubic, .returnUse = ReturnUse::MustUse },
	{ .name = "in_quart", .func = BuiltInNode_Ease_InQuart, .returnUse = ReturnUse::MustUse },
	{ .name = "out_quart", .func = BuiltInNode_Ease_OutQuart, .returnUse = ReturnUse::MustUse },
	{ .name = "in_out_quart", .func = BuiltInNode_Ease_InOutQuart, .returnUse = ReturnUse::MustUse },
	{ .name = "in_quint", .func = BuiltInNode_Ease_InQuint, .returnUse = ReturnUse::MustUse },
	{ .name = "out_quint", .func = BuiltInNode_Ease_OutQuint, .returnUse = ReturnUse::MustUse },
	{ .name = "in_out_quint", .func = BuiltInNode_Ease_InOutQuint, .returnUse = ReturnUse::MustUse },
	{ .name = "in_sine", .func = BuiltInNode_Ease_InSine, .returnUse = ReturnUse::MustUse },
	{ .name = "out_sine", .func = BuiltInNode_Ease_OutSine, .returnUse = ReturnUse::MustUse },
	{ .name = "in_out_sine", .func = BuiltInNode_Ease_InOutSine, .returnUse = ReturnUse::MustUse },
	{ .name = "in_circ", .func = BuiltInNode_Ease_InCirc, .returnUse = ReturnUse::MustUse },
	{ .name = "out_circ", .func = BuiltInNode_Ease_OutCirc, .returnUse = ReturnUse::MustUse },
	{ .name = "in_out_circ", .func = BuiltInNode_Ease_InOutCirc, .returnUse = ReturnUse::MustUse },
	{ .name = "in_expo", .func = BuiltInNode_Ease_InExpo, .returnUse = ReturnUse::MustUse },
	{ .name = "out_expo", .func = BuiltInNode_Ease_OutExpo, .returnUse = ReturnUse::MustUse },
	{ .name = "in_out_expo", .func = BuiltInNode_Ease_InOutExpo, .returnUse = ReturnUse::MustUse },
	{ .name = "in_elastic", .func = BuiltInNode_Ease_InElastic, .returnUse = ReturnUse::MustUse },
	{ .name = "out_elastic", .func = BuiltInNode_Ease_OutElastic, .returnUse = ReturnUse::MustUse },
	{ .name = "in_out_elastic", .func = BuiltInNode_Ease_InOutElastic, .returnUse = ReturnUse::MustUse },
	{ .name = "in_back", .func = BuiltInNode_Ease_InBack, .returnUse = ReturnUse::MustUse },
	{ .name = "out_back", .func = BuiltInNode_Ease_OutBack, .returnUse = ReturnUse::MustUse },
	{ .name = "in_out_back", .func = BuiltInNode_Ease_InOutBack, .returnUse = ReturnUse::MustUse },
	{ .name = "in_bounce", .func = BuiltInNode_Ease_InBounce, .returnUse = ReturnUse::MustUse },
	{ .name = "out_bounce", .func = BuiltInNode_Ease_OutBounce, .returnUse = ReturnUse::MustUse },
	{ .name = "in_out_bounce", .func = BuiltInNode_Ease_InOutBounce, .returnUse = ReturnUse::MustUse },
	{ .name = "ease", .func = BuiltInNode_Ease_Ease, .returnUse = ReturnUse::MustUse },
};

static_assert( ARRAY_LENGTH( BUILTIN_FUNCTIONS ) == static_cast<u64>( BuiltinFunctionID::Total ) );

const std::unordered_map<std::string, BuiltinFunctionID> BUILTIN_FUNCTIONS_MAP = []
{
	std::unordered_map<std::string, BuiltinFunctionID> entries;
	entries.reserve( static_cast<u64>( BuiltinFunctionID::Total ) );

	for ( i32 i = 0, count = static_cast<i32>( BuiltinFunctionID::Total ); i < count; ++i )
		entries.emplace( BUILTIN_FUNCTIONS[ i ].name, static_cast<BuiltinFunctionID>( i ) );

	return entries;
}();
