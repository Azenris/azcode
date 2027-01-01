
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
#include "modules/azcode_module.h"

static Value BuiltInNode_Count( Interpreter *interpreter, Value &self, Node *args )
{
	interpreter->expect_arg( "count", args, 0 );
	Value &value = self.deref();
	if ( value.type == ValueType::Struct )
		return static_cast<i64>( value.map.size() );
	if ( value.type == ValueType::Binary )
		return static_cast<i64>( value.binary.size() );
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
	{ .name = "os.mkdir", .func = BuiltInNode_Struct_OS_MkDir, .returnUse = ReturnUse::Optional },
	{ .name = "os.rm", .func = BuiltInNode_Struct_OS_Rm, .returnUse = ReturnUse::Optional },
	{ .name = "os.open", .func = BuiltInNode_Struct_OS_Open, .returnUse = ReturnUse::MustAssign },
	{ .name = "os.close", .func = BuiltInNode_Struct_OS_Close, .returnUse = ReturnUse::Optional },
	{ .name = "os.exists", .func = BuiltInNode_Struct_OS_Exists, .returnUse = ReturnUse::MustUse },
	{ .name = "os.file_size", .func = BuiltInNode_Struct_OS_FileSize, .returnUse = ReturnUse::MustUse },
	{ .name = "os.read", .func = BuiltInNode_Struct_OS_Read, .returnUse = ReturnUse::Optional },
	{ .name = "os.read_line", .func = BuiltInNode_Struct_OS_ReadLine, .returnUse = ReturnUse::Optional },
	{ .name = "os.read_file", .func = BuiltInNode_Struct_OS_ReadFile, .returnUse = ReturnUse::MustUse },
	{ .name = "os.write", .func = BuiltInNode_Struct_OS_Write, .returnUse = ReturnUse::Optional },
	{ .name = "os.write_line", .func = BuiltInNode_Struct_OS_WriteLine, .returnUse = ReturnUse::Optional },
	{ .name = "os.get_time", .func = BuiltInNode_Struct_OS_GetTime, .returnUse = ReturnUse::MustUse },
	{ .name = "os.get_date", .func = BuiltInNode_Struct_OS_GetDate, .returnUse = ReturnUse::MustUse },
	{ .name = "os.get_timer", .func = BuiltInNode_Struct_OS_GetTimer, .returnUse = ReturnUse::MustUse },
	{ .name = "os.list", .func = BuiltInNode_Struct_OS_List, .returnUse = ReturnUse::MustUse },
	{ .name = "os.entry_type", .func = BuiltInNode_Struct_OS_EntryType, .returnUse = ReturnUse::MustUse },
	{ .name = "os.structure", .func = BuiltInNode_Struct_OS_Structure, .returnUse = ReturnUse::MustUse },
	{ .name = "os.copy", .func = BuiltInNode_Struct_OS_Copy, .returnUse = ReturnUse::Optional },
	{ .name = "os.move", .func = BuiltInNode_Struct_OS_Move, .returnUse = ReturnUse::Optional },
	{ .name = "os.archive", .func = BuiltInNode_Struct_OS_Archive, .returnUse = ReturnUse::Optional },
	{ .name = "net.init", .func = BuiltInNode_Struct_NET_Init, .returnUse = ReturnUse::Optional },
	{ .name = "net.quit", .func = BuiltInNode_Struct_NET_Quit, .returnUse = ReturnUse::Optional },
	{ .name = "net.sockopen", .func = BuiltInNode_Struct_NET_SockOpen, .returnUse = ReturnUse::MustAssign },
	{ .name = "net.sockvalid", .func = BuiltInNode_Struct_NET_SockValid, .returnUse = ReturnUse::MustUse },
	{ .name = "net.sockclose", .func = BuiltInNode_Struct_NET_SockClose, .returnUse = ReturnUse::Optional },
	{ .name = "net.socktimeout", .func = BuiltInNode_Struct_NET_SockTimeout, .returnUse = ReturnUse::Optional },
	{ .name = "net.sockname", .func = BuiltInNode_Struct_NET_SockName, .returnUse = ReturnUse::MustUse },
	{ .name = "net.bind", .func = BuiltInNode_Struct_NET_Bind, .returnUse = ReturnUse::Optional },
	{ .name = "net.listen", .func = BuiltInNode_Struct_NET_Listen, .returnUse = ReturnUse::MustAssign },
	{ .name = "net.connect", .func = BuiltInNode_Struct_NET_Connect, .returnUse = ReturnUse::Optional },
	{ .name = "net.send", .func = BuiltInNode_Struct_NET_Send, .returnUse = ReturnUse::Optional },
	{ .name = "net.recv", .func = BuiltInNode_Struct_NET_Recv, .returnUse = ReturnUse::MustUse },
	{ .name = "math.abs", .func = BuiltInNode_Struct_MATH_Abs, .returnUse = ReturnUse::MustUse },
	{ .name = "math.ceil", .func = BuiltInNode_Struct_MATH_Ceil, .returnUse = ReturnUse::MustUse },
	{ .name = "math.floor", .func = BuiltInNode_Struct_MATH_Floor, .returnUse = ReturnUse::MustUse },
	{ .name = "math.round", .func = BuiltInNode_Struct_MATH_Round, .returnUse = ReturnUse::MustUse },
	{ .name = "math.trunc", .func = BuiltInNode_Struct_MATH_Trunc, .returnUse = ReturnUse::MustUse },
	{ .name = "math.frac", .func = BuiltInNode_Struct_MATH_Frac, .returnUse = ReturnUse::MustUse },
	{ .name = "math.sign", .func = BuiltInNode_Struct_MATH_Sign, .returnUse = ReturnUse::MustUse },
	{ .name = "math.sqrt", .func = BuiltInNode_Struct_MATH_Sqrt, .returnUse = ReturnUse::MustUse },
	{ .name = "math.cbrt", .func = BuiltInNode_Struct_MATH_Cbrt, .returnUse = ReturnUse::MustUse },
	{ .name = "math.exp", .func = BuiltInNode_Struct_MATH_Exp, .returnUse = ReturnUse::MustUse },
	{ .name = "math.exp2", .func = BuiltInNode_Struct_MATH_Exp2, .returnUse = ReturnUse::MustUse },
	{ .name = "math.log", .func = BuiltInNode_Struct_MATH_Log, .returnUse = ReturnUse::MustUse },
	{ .name = "math.log10", .func = BuiltInNode_Struct_MATH_Log10, .returnUse = ReturnUse::MustUse },
	{ .name = "math.log2", .func = BuiltInNode_Struct_MATH_Log2, .returnUse = ReturnUse::MustUse },
	{ .name = "math.pow", .func = BuiltInNode_Struct_MATH_Pow, .returnUse = ReturnUse::MustUse },
	{ .name = "math.sin", .func = BuiltInNode_Struct_MATH_Sin, .returnUse = ReturnUse::MustUse },
	{ .name = "math.cos", .func = BuiltInNode_Struct_MATH_Cos, .returnUse = ReturnUse::MustUse },
	{ .name = "math.tan", .func = BuiltInNode_Struct_MATH_Tan, .returnUse = ReturnUse::MustUse },
	{ .name = "math.asin", .func = BuiltInNode_Struct_MATH_Asin, .returnUse = ReturnUse::MustUse },
	{ .name = "math.acos", .func = BuiltInNode_Struct_MATH_Acos, .returnUse = ReturnUse::MustUse },
	{ .name = "math.atan", .func = BuiltInNode_Struct_MATH_Atan, .returnUse = ReturnUse::MustUse },
	{ .name = "math.atan2", .func = BuiltInNode_Struct_MATH_Atan2, .returnUse = ReturnUse::MustUse },
	{ .name = "math.sinh", .func = BuiltInNode_Struct_MATH_Sinh, .returnUse = ReturnUse::MustUse },
	{ .name = "math.cosh", .func = BuiltInNode_Struct_MATH_Cosh, .returnUse = ReturnUse::MustUse },
	{ .name = "math.tanh", .func = BuiltInNode_Struct_MATH_Tanh, .returnUse = ReturnUse::MustUse },
	{ .name = "math.hypot", .func = BuiltInNode_Struct_MATH_Hypot, .returnUse = ReturnUse::MustUse },
	{ .name = "math.min", .func = BuiltInNode_Struct_MATH_Min, .returnUse = ReturnUse::MustUse },
	{ .name = "math.max", .func = BuiltInNode_Struct_MATH_Max, .returnUse = ReturnUse::MustUse },
	{ .name = "math.clamp", .func = BuiltInNode_Struct_MATH_Clamp, .returnUse = ReturnUse::MustUse },
	{ .name = "math.next_power_of_2", .func = BuiltInNode_Struct_MATH_NextPowerOf2, .returnUse = ReturnUse::MustUse },
	{ .name = "math.is_power_of_2", .func = BuiltInNode_Struct_MATH_IsPowerOf2, .returnUse = ReturnUse::MustUse },
	{ .name = "hash.crc32", .func = BuiltInNode_Struct_HASH_CRC32, .returnUse = ReturnUse::MustUse },
	{ .name = "hash.fnv_1a", .func = BuiltInNode_Struct_HASH_FNV1a, .returnUse = ReturnUse::MustUse },
	{ .name = "hash.murmur", .func = BuiltInNode_Struct_HASH_Murmur, .returnUse = ReturnUse::MustUse },
	{ .name = "hash.sha1", .func = BuiltInNode_Struct_HASH_SHA1, .returnUse = ReturnUse::MustUse },
	{ .name = "hash.sha224", .func = BuiltInNode_Struct_HASH_SHA224, .returnUse = ReturnUse::MustUse },
	{ .name = "hash.sha256", .func = BuiltInNode_Struct_HASH_SHA256, .returnUse = ReturnUse::MustUse },
	{ .name = "hash.sha384", .func = BuiltInNode_Struct_HASH_SHA384, .returnUse = ReturnUse::MustUse },
	{ .name = "hash.sha512", .func = BuiltInNode_Struct_HASH_SHA512, .returnUse = ReturnUse::MustUse },
	{ .name = "hash.ripemd160", .func = BuiltInNode_Struct_HASH_RIPEMD160, .returnUse = ReturnUse::MustUse },
	{ .name = "base64.encode", .func = BuiltInNode_Struct_BASE64_Encode, .returnUse = ReturnUse::MustUse },
	{ .name = "base64.decode", .func = BuiltInNode_Struct_BASE64_Decode, .returnUse = ReturnUse::MustUse },
	{ .name = "base64.encode_bound", .func = BuiltInNode_Struct_BASE64_EncodeBound, .returnUse = ReturnUse::MustUse },
	{ .name = "zlib.compress", .func = BuiltInNode_Struct_ZLIB_Compress, .returnUse = ReturnUse::MustUse },
	{ .name = "zlib.uncompress", .func = BuiltInNode_Struct_ZLIB_Uncompress, .returnUse = ReturnUse::MustUse },
	{ .name = "zlib.compress_bound", .func = BuiltInNode_Struct_ZLIB_CompressBound, .returnUse = ReturnUse::MustUse },
	{ .name = "random.set_seed", .func = BuiltInNode_Struct_RANDOM_SetSeed, .returnUse = ReturnUse::Optional },
	{ .name = "random.get_state", .func = BuiltInNode_Struct_RANDOM_GetState, .returnUse = ReturnUse::MustUse },
	{ .name = "random.i32", .func = BuiltInNode_Struct_RANDOM_I32, .returnUse = ReturnUse::MustUse },
	{ .name = "random.i32_range", .func = BuiltInNode_Struct_RANDOM_I32Range, .returnUse = ReturnUse::MustUse },
	{ .name = "random.i64", .func = BuiltInNode_Struct_RANDOM_I64, .returnUse = ReturnUse::MustUse },
	{ .name = "random.i64_range", .func = BuiltInNode_Struct_RANDOM_I64Range, .returnUse = ReturnUse::MustUse },
	{ .name = "random.f32", .func = BuiltInNode_Struct_RANDOM_F32, .returnUse = ReturnUse::MustUse },
	{ .name = "random.f32_range", .func = BuiltInNode_Struct_RANDOM_F32Range, .returnUse = ReturnUse::MustUse },
	{ .name = "random.f64", .func = BuiltInNode_Struct_RANDOM_F64, .returnUse = ReturnUse::MustUse },
	{ .name = "random.f64_range", .func = BuiltInNode_Struct_RANDOM_F64Range, .returnUse = ReturnUse::MustUse },
	{ .name = "random.iproc", .func = BuiltInNode_Struct_RANDOM_IProc, .returnUse = ReturnUse::MustUse },
	{ .name = "random.proc", .func = BuiltInNode_Struct_RANDOM_Proc, .returnUse = ReturnUse::MustUse },
	{ .name = "reflect.global_count", .func = BuiltInNode_Reflect_GlobalCount, .returnUse = ReturnUse::MustUse },
	{ .name = "reflect.local_count", .func = BuiltInNode_Reflect_LocalCount, .returnUse = ReturnUse::MustUse },
	{ .name = "reflect.global_names", .func = BuiltInNode_Reflect_GlobalNames, .returnUse = ReturnUse::MustUse },
	{ .name = "reflect.local_names", .func = BuiltInNode_Reflect_LocalNames, .returnUse = ReturnUse::MustUse },
	{ .name = "reflect.global_variables", .func = BuiltInNode_Reflect_GlobalVariables, .returnUse = ReturnUse::MustUse },
	{ .name = "reflect.local_variables", .func = BuiltInNode_Reflect_LocalVariables, .returnUse = ReturnUse::MustUse },
	{ .name = "reflect.variable_type", .func = BuiltInNode_Reflect_VariableType, .returnUse = ReturnUse::MustUse },
	{ .name = "reflect.delete_global", .func = BuiltInNode_Reflect_DeleteGlobal, .returnUse = ReturnUse::Optional },
	{ .name = "ease.linear", .func = BuiltInNode_Ease_Linear, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_quad", .func = BuiltInNode_Ease_InQuad, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.out_quad", .func = BuiltInNode_Ease_OutQuad, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_out_quad", .func = BuiltInNode_Ease_InOutQuad, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_cubic", .func = BuiltInNode_Ease_InCubic, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.out_cubic", .func = BuiltInNode_Ease_OutCubic, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_out_cubic", .func = BuiltInNode_Ease_InOutCubic, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_quart", .func = BuiltInNode_Ease_InQuart, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.out_quart", .func = BuiltInNode_Ease_OutQuart, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_out_quart", .func = BuiltInNode_Ease_InOutQuart, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_quint", .func = BuiltInNode_Ease_InQuint, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.out_quint", .func = BuiltInNode_Ease_OutQuint, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_out_quint", .func = BuiltInNode_Ease_InOutQuint, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_sine", .func = BuiltInNode_Ease_InSine, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.out_sine", .func = BuiltInNode_Ease_OutSine, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_out_sine", .func = BuiltInNode_Ease_InOutSine, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_circ", .func = BuiltInNode_Ease_InCirc, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.out_circ", .func = BuiltInNode_Ease_OutCirc, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_out_circ", .func = BuiltInNode_Ease_InOutCirc, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_expo", .func = BuiltInNode_Ease_InExpo, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.out_expo", .func = BuiltInNode_Ease_OutExpo, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_out_expo", .func = BuiltInNode_Ease_InOutExpo, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_elastic", .func = BuiltInNode_Ease_InElastic, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.out_elastic", .func = BuiltInNode_Ease_OutElastic, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_out_elastic", .func = BuiltInNode_Ease_InOutElastic, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_back", .func = BuiltInNode_Ease_InBack, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.out_back", .func = BuiltInNode_Ease_OutBack, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_out_back", .func = BuiltInNode_Ease_InOutBack, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_bounce", .func = BuiltInNode_Ease_InBounce, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.out_bounce", .func = BuiltInNode_Ease_OutBounce, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.in_out_bounce", .func = BuiltInNode_Ease_InOutBounce, .returnUse = ReturnUse::MustUse },
	{ .name = "ease.ease", .func = BuiltInNode_Ease_Ease, .returnUse = ReturnUse::MustUse },
	{ .name = "azcode.version", .func = BuiltInNode_Struct_AZCODE_Version, .returnUse = ReturnUse::MustUse },
	{ .name = "azcode.print_version", .func = BuiltInNode_Struct_AZCODE_PrintVersion, .returnUse = ReturnUse::Optional },
	{ .name = "azcode.license", .func = BuiltInNode_Struct_AZCODE_License, .returnUse = ReturnUse::MustUse },
	{ .name = "azcode.print_license", .func = BuiltInNode_Struct_AZCODE_PrintLicense, .returnUse = ReturnUse::Optional },
	{ .name = "azcode.started", .func = BuiltInNode_Struct_AZCODE_Started, .returnUse = ReturnUse::MustUse },
	{ .name = "azcode.print_started", .func = BuiltInNode_Struct_AZCODE_PrintStarted, .returnUse = ReturnUse::Optional },
	{ .name = "azcode.runtime", .func = BuiltInNode_Struct_AZCODE_Runtime, .returnUse = ReturnUse::MustUse },
	{ .name = "azcode.print_runtime", .func = BuiltInNode_Struct_AZCODE_PrintRuntime, .returnUse = ReturnUse::Optional },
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
