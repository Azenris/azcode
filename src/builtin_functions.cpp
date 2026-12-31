
#include <algorithm>
#include <string>
#include <unordered_map>

#include "builtin_functions.h"
#include "interpreter.h"
#include "os.h"
#include "net.h"
#include "reflect.h"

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
	{ .name = "global_count", .func = BuiltInNode_Reflect_GlobalCount, .returnUse = ReturnUse::MustUse },
	{ .name = "local_count", .func = BuiltInNode_Reflect_LocalCount, .returnUse = ReturnUse::MustUse },
	{ .name = "global_names", .func = BuiltInNode_Reflect_GlobalNames, .returnUse = ReturnUse::MustUse },
	{ .name = "local_names", .func = BuiltInNode_Reflect_LocalNames, .returnUse = ReturnUse::MustUse },
	{ .name = "global_variables", .func = BuiltInNode_Reflect_GlobalVariables, .returnUse = ReturnUse::MustUse },
	{ .name = "local_variables", .func = BuiltInNode_Reflect_LocalVariables, .returnUse = ReturnUse::MustUse },
	{ .name = "variable_type", .func = BuiltInNode_Reflect_VariableType, .returnUse = ReturnUse::MustUse },
	{ .name = "delete_global", .func = BuiltInNode_Reflect_DeleteGlobal, .returnUse = ReturnUse::Optional },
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
