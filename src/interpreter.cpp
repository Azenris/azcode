
#include <chrono>
#include <cmath>
#include <iostream>
#include <print>
#include <thread>

#include "interpreter.h"
#include "builtin_functions.h"
#include "modules/os_module.h"
#include "modules/net_module.h"

static void breakable_codeblock( Interpreter *interpreter, Node *node, bool *flagBreak, bool *flagContinue, bool *flagReturn, Value *ret )
{
	*flagContinue = false;
	*flagBreak = false;
	*flagReturn = false;

	for ( auto child : node->children )
	{
		switch ( child->type )
		{
		case NodeID::Continue:
			*flagContinue = true;
			return;

		case NodeID::Break:
			*flagBreak = true;
			return;

		default:
			break;
		}

		*ret = interpreter->run_statement( child );

		if ( interpreter->hasReturn )
		{
			*flagReturn = true;
			if ( ret->deref().scope == interpreter->scope.size() )
				ret->unfold();
			return;
		}

		if ( ret->type == ValueType::Command )
		{
			switch ( ret->keywordID )
			{
			case KeywordID::Continue:
				*flagContinue = true;
				return;

			case KeywordID::Break:
				*flagBreak = true;
				return;

			default:
				break;
			}
		}
	}
}

static Value process_codeblock( Interpreter *interpreter, Node *node )
{
	interpreter->scope_push( node->value.get_as_i32( interpreter, node ), nullptr, node->scope, node );

	Value value;

	for ( auto child : node->children )
	{
		switch ( child->type )
		{
		case NodeID::Continue:
			interpreter->scope_pop();
			return KeywordID::Continue;

		case NodeID::Break:
			interpreter->scope_pop();
			return KeywordID::Break;

		default:
			break;
		}

		value = interpreter->run_statement( child );

		if ( interpreter->hasReturn )
		{
			// check if the value will go out of scope with the return
			// it will have to pass-by-value
			if ( value.deref().scope == interpreter->scope.size() )
				value.unfold();
			interpreter->scope_pop();
			return value;
		}

		if ( value.type == ValueType::Command )
		{
			switch ( value.keywordID )
			{
			case KeywordID::Continue:
			case KeywordID::Break:
				interpreter->scope_pop();
				return value;
			default:
				break;
			}
		}
	}

	interpreter->scope_pop();

	return value;
}

static std::string build_string( Interpreter *interpreter, Node *node, Node *stringNode, Node *argNodes, bool addNewline )
{
	Value value = interpreter->run( stringNode );
	Value &str = value.deref();

	if ( str.type != ValueType::StringLiteral || str.valueString.empty() )
		interpreter->fatal( RESULT_CODE_PRINT_FORMAT_UNEXPECTED, node, "Println format expected as a string." );

	std::string ret;
	std::vector<Value> args;

	ret.reserve( str.valueString.size() + argNodes->children.size() * 32 );
	args.reserve( argNodes->children.size() );

	for ( auto argNode : argNodes->children )
		args.push_back( interpreter->run( argNode ) );

	const std::string &format = str.valueString;
	u64 start = 0;
	i32 nextArg = 0;

	for ( u64 i = 0; i < format.size(); )
	{
		char c = format[ i ];

		if ( c == '%' )
		{
			if ( i + 1 < format.size() && format[ i + 1 ] == '%' )
			{
				ret.append( format, start, i - start );
				ret += '%';
				i += 2;
				start = i;
				continue;
			}

			char *end = nullptr;
			i32 num = 0;
			if ( i + 1 >= format.size() || to_int( &num, format.c_str() + i + 1, &end, 10 ) != ToIntResult::Success || num < 0 || num >= static_cast<i32>( args.size() ) )
				interpreter->fatal( RESULT_CODE_PRINT_FORMAT_TOKEN_ID_UNEXPECTED, "Println format token id unexpected." );

			ret.append( format, start, i - start );
			std::format_to( std::back_inserter( ret ), "{}", args[ num ] );
			i = static_cast<u64>( end - format.c_str() );
			start = i;
		}
		else if ( c == '{' )
		{
			if ( i + 1 < format.size() && format[ i + 1 ] == '{' )
			{
				ret.append( format, start, i - start );
				ret += '{';
				i += 2;
				start = i;
			}
			else if ( i + 1 < format.size() && format[ i + 1 ] == '}' )
			{
				if ( nextArg >= static_cast<i32>( args.size() ) )
					interpreter->fatal( RESULT_CODE_PRINT_FORMAT_TOKEN_ID_UNEXPECTED, "Println format expected more arguments." );

				ret.append( format, start, i - start );
				std::format_to( std::back_inserter( ret ), "{}", args[ nextArg++ ] );
				i += 2;
				start = i;
			}
			else
			{
				++i;
			}
		}
		else if ( c == '}' && i + 1 < format.size() && format[ i + 1 ] == '}' )
		{
			ret.append( format, start, i - start );
			ret += '}';
			i += 2;
			start = i;
		}
		else
		{
			++i;
		}
	}

	ret.append( format, start, format.size() - start );

	if ( addNewline )
		ret += '\n';

	return ret;
}

void Interpreter::set_args( i32 argc, char *argv[] )
{
	for ( i32 i = 0; i < argc; ++i )
		programArgs.push_back( argv[ i ] );
}

Value Interpreter::run( std::vector<std::string> files, Node *node )
{
	cleanup();

	filenames = std::move( files );

	builtInImports[ "args"_k ] = [this]( Value &target )
	{
		Value arr( ValueType::Arr );
		for ( auto arg : programArgs )
			arr.arr.push_back( arg );
		target = arr;
	};

	builtInImports[ "os"_k ] = []( Value &target )
	{
		Value lwo( ValueType::Struct );
		lwo.map[ "name"_k ] = OS_NAME;
		lwo.map[ "mkdir"_k ] = Value( BuiltinFunctionID::OSMkDir );
		lwo.map[ "rm"_k ] = Value( BuiltinFunctionID::OSRm );
		lwo.map[ "open"_k ] = Value( BuiltinFunctionID::OSOpen );
		lwo.map[ "close"_k ] = Value( BuiltinFunctionID::OSClose );
		lwo.map[ "exists"_k ] = Value( BuiltinFunctionID::OSExists );
		lwo.map[ "file_size"_k ] = Value( BuiltinFunctionID::OSFileSize );
		lwo.map[ "read"_k ] = Value( BuiltinFunctionID::OSRead );
		lwo.map[ "read_line"_k ] = Value( BuiltinFunctionID::OSReadLine );
		lwo.map[ "read_file"_k ] = Value( BuiltinFunctionID::OSReadFile );
		lwo.map[ "write"_k ] = Value( BuiltinFunctionID::OSWrite );
		lwo.map[ "write_line"_k ] = Value( BuiltinFunctionID::OSWriteLine );
		lwo.map[ "get_time"_k ] = Value( BuiltinFunctionID::OSGetTime );
		lwo.map[ "get_date"_k ] = Value( BuiltinFunctionID::OSGetDate );
		lwo.map[ "get_timer"_k ] = Value( BuiltinFunctionID::OSGetTimer );
		lwo.map[ "list"_k ] = Value( BuiltinFunctionID::OSList );
		lwo.map[ "entry_type"_k ] = Value( BuiltinFunctionID::OSEntryType );
		lwo.map[ "structure"_k ] = Value( BuiltinFunctionID::OSStructure );
		lwo.map[ "copy"_k ] = Value( BuiltinFunctionID::OSCopy );
		lwo.map[ "move"_k ] = Value( BuiltinFunctionID::OSMove );
		lwo.map[ "archive"_k ] = Value( BuiltinFunctionID::OSArchive );
		target = lwo;
	};

	builtInImports[ "net"_k ] = []( Value &target )
	{
		Value lwo( ValueType::Struct );
		lwo.map[ "init"_k ] = Value( BuiltinFunctionID::NetInit );
		lwo.map[ "quit"_k ] = Value( BuiltinFunctionID::NetQuit );
		lwo.map[ "sockopen"_k ] = Value( BuiltinFunctionID::NetSockOpen );
		lwo.map[ "sockvalid"_k ] = Value( BuiltinFunctionID::NetSockValid );
		lwo.map[ "sockclose"_k ] = Value( BuiltinFunctionID::NetSockClose );
		lwo.map[ "socktimeout"_k ] = Value( BuiltinFunctionID::NetSockTimeout );
		lwo.map[ "sockname"_k ] = Value( BuiltinFunctionID::NetSockName );
		lwo.map[ "bind"_k ] = Value( BuiltinFunctionID::NetBind );
		lwo.map[ "listen"_k ] = Value( BuiltinFunctionID::NetListen );
		lwo.map[ "connect"_k ] = Value( BuiltinFunctionID::NetConnect );
		lwo.map[ "send"_k ] = Value( BuiltinFunctionID::NetSend );
		lwo.map[ "recv"_k ] = Value( BuiltinFunctionID::NetRecv );
		target = lwo;
	};

	builtInImports[ "math"_k ] = []( Value &target )
	{
		Value lwo( ValueType::Struct );
		lwo.map[ "abs"_k ] = Value( BuiltinFunctionID::MathAbs );
		lwo.map[ "ceil"_k ] = Value( BuiltinFunctionID::MathCeil );
		lwo.map[ "floor"_k ] = Value( BuiltinFunctionID::MathFloor );
		lwo.map[ "round"_k ] = Value( BuiltinFunctionID::MathRound );
		lwo.map[ "trunc"_k ] = Value( BuiltinFunctionID::MathTrunc );
		lwo.map[ "frac"_k ] = Value( BuiltinFunctionID::MathFrac );
		lwo.map[ "sign"_k ] = Value( BuiltinFunctionID::MathSign );
		lwo.map[ "sqrt"_k ] = Value( BuiltinFunctionID::MathSqrt );
		lwo.map[ "cbrt"_k ] = Value( BuiltinFunctionID::MathCbrt );
		lwo.map[ "exp"_k ] = Value( BuiltinFunctionID::MathExp );
		lwo.map[ "exp2"_k ] = Value( BuiltinFunctionID::MathExp2 );
		lwo.map[ "log"_k ] = Value( BuiltinFunctionID::MathLog );
		lwo.map[ "log10"_k ] = Value( BuiltinFunctionID::MathLog10 );
		lwo.map[ "log2"_k ] = Value( BuiltinFunctionID::MathLog2 );
		lwo.map[ "pow"_k ] = Value( BuiltinFunctionID::MathPow );
		lwo.map[ "sin"_k ] = Value( BuiltinFunctionID::MathSin );
		lwo.map[ "cos"_k ] = Value( BuiltinFunctionID::MathCos );
		lwo.map[ "tan"_k ] = Value( BuiltinFunctionID::MathTan );
		lwo.map[ "asin"_k ] = Value( BuiltinFunctionID::MathAsin );
		lwo.map[ "acos"_k ] = Value( BuiltinFunctionID::MathAcos );
		lwo.map[ "atan"_k ] = Value( BuiltinFunctionID::MathAtan );
		lwo.map[ "atan2"_k ] = Value( BuiltinFunctionID::MathAtan2 );
		lwo.map[ "sinh"_k ] = Value( BuiltinFunctionID::MathSinh );
		lwo.map[ "cosh"_k ] = Value( BuiltinFunctionID::MathCosh );
		lwo.map[ "tanh"_k ] = Value( BuiltinFunctionID::MathTanh );
		lwo.map[ "hypot"_k ] = Value( BuiltinFunctionID::MathHypot );
		lwo.map[ "min"_k ] = Value( BuiltinFunctionID::MathMin );
		lwo.map[ "max"_k ] = Value( BuiltinFunctionID::MathMax );
		lwo.map[ "clamp"_k ] = Value( BuiltinFunctionID::MathClamp );
		lwo.map[ "next_power_of_2"_k ] = Value( BuiltinFunctionID::MathNextPowerOf2 );
		lwo.map[ "is_power_of_2"_k ] = Value( BuiltinFunctionID::MathIsPowerOf2 );
		target = lwo;
	};

	builtInImports[ "hash"_k ] = []( Value &target )
	{
		Value lwo( ValueType::Struct );
		lwo.map[ "crc32"_k ] = Value( BuiltinFunctionID::HashCrc32 );
		lwo.map[ "fnv_1a"_k ] = Value( BuiltinFunctionID::HashFnv1a );
		lwo.map[ "murmur"_k ] = Value( BuiltinFunctionID::HashMurmur );
		lwo.map[ "sha1"_k ] = Value( BuiltinFunctionID::HashSha1 );
		lwo.map[ "sha224"_k ] = Value( BuiltinFunctionID::HashSha224 );
		lwo.map[ "sha256"_k ] = Value( BuiltinFunctionID::HashSha256 );
		lwo.map[ "sha384"_k ] = Value( BuiltinFunctionID::HashSha384 );
		lwo.map[ "sha512"_k ] = Value( BuiltinFunctionID::HashSha512 );
		lwo.map[ "ripemd160"_k ] = Value( BuiltinFunctionID::HashRipemd160 );
		target = lwo;
	};

	builtInImports[ "base64"_k ] = []( Value &target )
	{
		Value lwo( ValueType::Struct );
		lwo.map[ "encode"_k ] = Value( BuiltinFunctionID::Base64Encode );
		lwo.map[ "decode"_k ] = Value( BuiltinFunctionID::Base64Decode );
		lwo.map[ "encode_bound"_k ] = Value( BuiltinFunctionID::Base64EncodeBound );
		target = lwo;
	};

	builtInImports[ "zlib"_k ] = []( Value &target )
	{
		Value lwo( ValueType::Struct );
		lwo.map[ "compress"_k ] = Value( BuiltinFunctionID::ZlibCompress );
		lwo.map[ "uncompress"_k ] = Value( BuiltinFunctionID::ZlibUncompress );
		lwo.map[ "compress_bound"_k ] = Value( BuiltinFunctionID::ZlibCompressBound );
		lwo.map[ "ZLIB_OK"_k ] = static_cast<i32>( ::zlib::ZLIB_OK );
		lwo.map[ "ZLIB_STREAM_END"_k ] = static_cast<i32>( ::zlib::ZLIB_STREAM_END );
		lwo.map[ "ZLIB_NEED_DICT"_k ] = static_cast<i32>( ::zlib::ZLIB_NEED_DICT );
		lwo.map[ "ZLIB_STREAM_ERROR"_k ] = static_cast<i32>( ::zlib::ZLIB_STREAM_ERROR );
		lwo.map[ "ZLIB_DATA_ERROR"_k ] = static_cast<i32>( ::zlib::ZLIB_DATA_ERROR );
		lwo.map[ "ZLIB_MEM_ERROR"_k ] = static_cast<i32>( ::zlib::ZLIB_MEM_ERROR );
		lwo.map[ "ZLIB_BUF_ERROR"_k ] = static_cast<i32>( ::zlib::ZLIB_BUF_ERROR );
		lwo.map[ "ZLIB_VERSION_ERROR"_k ] = static_cast<i32>( ::zlib::ZLIB_VERSION_ERROR );
		lwo.map[ "ZLIB_INPUT_ERROR"_k ] = static_cast<i32>( ::zlib::ZLIB_INPUT_ERROR );
		lwo.map[ "ZLIB_UNKNOWN"_k ] = static_cast<i32>( ::zlib::ZLIB_UNKNOWN );
		target = lwo;
	};

	builtInImports[ "random"_k ] = []( Value &target )
	{
		Value lwo( ValueType::Struct );
		lwo.map[ "set_seed"_k ] = Value( BuiltinFunctionID::RandomSetSeed );
		lwo.map[ "get_state"_k ] = Value( BuiltinFunctionID::RandomGetState );
		lwo.map[ "i32"_k ] = Value( BuiltinFunctionID::RandomI32 );
		lwo.map[ "i32_range"_k ] = Value( BuiltinFunctionID::RandomI32Range );
		lwo.map[ "i64"_k ] = Value( BuiltinFunctionID::RandomI64 );
		lwo.map[ "i64_range"_k ] = Value( BuiltinFunctionID::RandomI64Range );
		lwo.map[ "f32"_k ] = Value( BuiltinFunctionID::RandomF32 );
		lwo.map[ "f32_range"_k ] = Value( BuiltinFunctionID::RandomF32Range );
		lwo.map[ "f64"_k ] = Value( BuiltinFunctionID::RandomF64 );
		lwo.map[ "f64_range"_k ] = Value( BuiltinFunctionID::RandomF64Range );
		lwo.map[ "iproc"_k ] = Value( BuiltinFunctionID::RandomIProc );
		lwo.map[ "proc"_k ] = Value( BuiltinFunctionID::RandomProc );
		target = lwo;
	};

	builtInImports[ "ease"_k ] = []( Value &target )
	{
		Value lwo( ValueType::Struct );
		lwo.map[ "ease"_k ] = Value( BuiltinFunctionID::Ease );
		lwo.map[ "linear"_k ] = Value( BuiltinFunctionID::EaseLinear );
		lwo.map[ "in_quad"_k ] = Value( BuiltinFunctionID::EaseInQuad );
		lwo.map[ "out_quad"_k ] = Value( BuiltinFunctionID::EaseOutQuad );
		lwo.map[ "in_out_quad"_k ] = Value( BuiltinFunctionID::EaseInOutQuad );
		lwo.map[ "in_cubic"_k ] = Value( BuiltinFunctionID::EaseInCubic );
		lwo.map[ "out_cubic"_k ] = Value( BuiltinFunctionID::EaseOutCubic );
		lwo.map[ "in_out_cubic"_k ] = Value( BuiltinFunctionID::EaseInOutCubic );
		lwo.map[ "in_quart"_k ] = Value( BuiltinFunctionID::EaseInQuart );
		lwo.map[ "out_quart"_k ] = Value( BuiltinFunctionID::EaseOutQuart );
		lwo.map[ "in_out_quart"_k ] = Value( BuiltinFunctionID::EaseInOutQuart );
		lwo.map[ "in_quint"_k ] = Value( BuiltinFunctionID::EaseInQuint );
		lwo.map[ "out_quint"_k ] = Value( BuiltinFunctionID::EaseOutQuint );
		lwo.map[ "in_out_quint"_k ] = Value( BuiltinFunctionID::EaseInOutQuint );
		lwo.map[ "in_sine"_k ] = Value( BuiltinFunctionID::EaseInSine );
		lwo.map[ "out_sine"_k ] = Value( BuiltinFunctionID::EaseOutSine );
		lwo.map[ "in_out_sine"_k ] = Value( BuiltinFunctionID::EaseInOutSine );
		lwo.map[ "in_circ"_k ] = Value( BuiltinFunctionID::EaseInCirc );
		lwo.map[ "out_circ"_k ] = Value( BuiltinFunctionID::EaseOutCirc );
		lwo.map[ "in_out_circ"_k ] = Value( BuiltinFunctionID::EaseInOutCirc );
		lwo.map[ "in_expo"_k ] = Value( BuiltinFunctionID::EaseInExpo );
		lwo.map[ "out_expo"_k ] = Value( BuiltinFunctionID::EaseOutExpo );
		lwo.map[ "in_out_expo"_k ] = Value( BuiltinFunctionID::EaseInOutExpo );
		lwo.map[ "in_elastic"_k ] = Value( BuiltinFunctionID::EaseInElastic );
		lwo.map[ "out_elastic"_k ] = Value( BuiltinFunctionID::EaseOutElastic );
		lwo.map[ "in_out_elastic"_k ] = Value( BuiltinFunctionID::EaseInOutElastic );
		lwo.map[ "in_back"_k ] = Value( BuiltinFunctionID::EaseInBack );
		lwo.map[ "out_back"_k ] = Value( BuiltinFunctionID::EaseOutBack );
		lwo.map[ "in_out_back"_k ] = Value( BuiltinFunctionID::EaseInOutBack );
		lwo.map[ "in_bounce"_k ] = Value( BuiltinFunctionID::EaseInBounce );
		lwo.map[ "out_bounce"_k ] = Value( BuiltinFunctionID::EaseOutBounce );
		lwo.map[ "in_out_bounce"_k ] = Value( BuiltinFunctionID::EaseInOutBounce );
		target = lwo;
	};

	builtInImports[ "reflect"_k ] = []( Value &target )
	{
		Value lwo( ValueType::Struct );
		lwo.map[ "global_count"_k ] = Value( BuiltinFunctionID::ReflectGlobalCount );
		lwo.map[ "local_count"_k ] = Value( BuiltinFunctionID::ReflectLocalCount );
		lwo.map[ "global_names"_k ] = Value( BuiltinFunctionID::ReflectGlobalNames );
		lwo.map[ "local_names"_k ] = Value( BuiltinFunctionID::ReflectLocalNames );
		lwo.map[ "global_variables"_k ] = Value( BuiltinFunctionID::ReflectGlobalVariables );
		lwo.map[ "local_variables"_k ] = Value( BuiltinFunctionID::ReflectLocalVariables );
		lwo.map[ "variable_type"_k ] = Value( BuiltinFunctionID::ReflectVariableType );
		lwo.map[ "delete_global"_k ] = Value( BuiltinFunctionID::ReflectDeleteGlobal );
		target = lwo;
	};

	builtInImports[ "azcode"_k ] = []( Value &target )
	{
		Value lwo( ValueType::Struct );
		lwo.map[ "version"_k ] = Value( BuiltinFunctionID::AzcodeVersion );
		lwo.map[ "print_version"_k ] = Value( BuiltinFunctionID::AzcodePrintVersion );
		lwo.map[ "license"_k ] = Value( BuiltinFunctionID::AzcodeLicense );
		lwo.map[ "print_license"_k ] = Value( BuiltinFunctionID::AzcodePrintLicense );
		lwo.map[ "started"_k ] = Value( BuiltinFunctionID::AzcodeStarted );
		lwo.map[ "print_started"_k ] = Value( BuiltinFunctionID::AzcodePrintStarted );
		lwo.map[ "runtime"_k ] = Value( BuiltinFunctionID::AzcodeRuntime );
		lwo.map[ "print_runtime"_k ] = Value( BuiltinFunctionID::AzcodePrintRuntime );
		target = lwo;
	};

	return run( node );
}

Value Interpreter::run_statement( Node *node )
{
	Value value = run( node );

	if ( node->type == NodeID::FunctionCall && value.returnUse != ReturnUse::Optional )
		fatal( RESULT_CODE_RETURN_VALUE_NOT_USED, node, "You forgot to use the return value of this call." );

	return value;
}

Value Interpreter::run_assignment_value( Node *node )
{
	Node *previousTarget = directAssignmentTarget;
	directAssignmentTarget = ( node->type == NodeID::FunctionCall ) ? node : nullptr;
	Value value = run( node );
	directAssignmentTarget = previousTarget;
	return value;
}

Value Interpreter::run( Node *node )
{
	switch ( node->type )
	{
	case NodeID::Entry:
		{
			// first scope is the globals
			scope_push( node->value.get_as_i32( this, node ), nullptr, node->scope, node );
			Value value;
			for ( auto child : node->children )
			{
				value = run_statement( child );
				if ( hasReturn )
				{
					i64 resultCode = value.get_as_i64( this, child );
					scope_pop();
					hasReturn = false;
					return resultCode;
				}
			}
			return value;
		}
		break;

	case NodeID::Block:
		return process_codeblock( this, node );

	case NodeID::CreateIdentifier:
		return &get_or_create_value( node );

	case NodeID::Identifier:
		return &get_value( node );

	case NodeID::GlobalIdentifier:
		{
			Value *value = scope[ 0 ].variables[ node->value.get_as_i32( this, node ) ];
			if ( !value )
				fatal( RESULT_CODE_VARIABLE_UNKNOWN, "Variable unknown \"{}\" {}", node->value.valueString, fail_at( node ) );
			if ( !node->children.empty() )
				value = chain_access( node, value );
			if ( !value )
				fatal( RESULT_CODE_VARIABLE_UNKNOWN, "Variable unknown \"{}\" {}", node->value.valueString, fail_at( node ) );
			return value;
		}

	case NodeID::LocalIdentifier:
		{
			Value *value = &get_local_value( node );
			if ( !node->children.empty() )
				value = chain_access( node, value );
			if ( !value )
				fatal( RESULT_CODE_VARIABLE_UNKNOWN, "Variable unknown \"{}\" {}", node->value.valueString, fail_at( node ) );
			return value;
		}

	case NodeID::IndexedFunction:
		return Value( static_cast<BuiltinFunctionID>( node->value.get_as_i32( this, node ) ) );

	case NodeID::StringLiteral:
		return node->value;

	case NodeID::Number:
		return node->value;

	case NodeID::CreateStruct:
		{
			Value lwo( ValueType::Struct );
			// provided initialisation data
			for ( auto child : node->children )
			{
				switch ( child->type )
				{
				case NodeID::DeclFunc:
					lwo.map[ child->left->value.valueString ] = child;
					break;

				case NodeID::Assignment:
					lwo.map[ child->left->value.valueString ] = run_assignment_value( child->right );
					break;

				default:
					fatal( RESULT_CODE_UNEXPECTED_STRUCT_ASSIGNMENT_TYPE, child, "Unexpected struct assignment type \"{}\"", child->type );
				}
			}
			return lwo;
		}

	case NodeID::CreateArray:
		{
			Value arr( ValueType::Arr );
			// provided initialisation data
			for ( auto child : node->children )
				arr.arr.push_back( run( child ) );
			return arr;
		}
		break;

	case NodeID::ArrayAccess:
		return run( node->left )[ run( node->right ).get_as_i64( this, node ) ];

	case NodeID::Assignment:
		{
			Node *left = node->left;
			if ( left->type == NodeID::GlobalIdentifier && left->children.empty() )
			{
				Value *&slot = scope[ 0 ].variables[ left->value.get_as_i32( this, left ) ];
				if ( !slot )
				{
					slot = valueArena.create();
					if ( !slot )
						fatal( RESULT_CODE_RAN_OUT_OF_MEMORY, "Ran out of memory for new values." );
					// Global scope is index 0; Value::scope stores the scope stack size
					// at creation, so global-owned values use 0 + 1.
					slot->scope = 1;
				}
				*slot = run_assignment_value( node->right );
				return *slot;
			}
			if ( !left->children.empty() && ( left->type == NodeID::GlobalIdentifier || left->type == NodeID::LocalIdentifier ) )
			{
				Value *base = ( left->type == NodeID::GlobalIdentifier )
					? scope[ 0 ].variables[ left->value.get_as_i32( this, left ) ]
					: &get_local_value( left );
				Value *value = chain_access( left, base, true );
				*value = run_assignment_value( node->right );
				return *value;
			}
			return run( left ) = run_assignment_value( node->right );
		}

	case NodeID::Operation:
		switch ( node->token->id )
		{
		case TokenID::Minus:				return run( node->left ) - run( node->right );
		case TokenID::Plus:					return run( node->left ) + run( node->right );
		case TokenID::Divide:				return run( node->left ) / run( node->right );
		case TokenID::Asterisk:				return run( node->left ) * run( node->right );
		case TokenID::Amp:					return run( node->left ) & run( node->right );
		case TokenID::Pipe:					return run( node->left ) | run( node->right );
		case TokenID::Hat:					return run( node->left ) ^ run( node->right );
		case TokenID::Percent:				return run( node->left ) % run( node->right );
		case TokenID::DoubleAssign:			return run( node->left ) == run( node->right );
		case TokenID::ExclamationAssign:	return run( node->left ) != run( node->right );
		case TokenID::GreaterThan:			return run( node->left ) > run( node->right );
		case TokenID::GreaterOrEqual:		return run( node->left ) >= run( node->right );
		case TokenID::LesserThan:			return run( node->left ) < run( node->right );
		case TokenID::LesserOrEqual:		return run( node->left ) <= run( node->right );
		default:
			fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, node, "Unexpected operation \"{}\"", *node->token );
		}
		break;

	case NodeID::UnaryOperation:
		switch ( node->token->id )
		{
		case TokenID::Minus: return -run( node->left );
		case TokenID::Plus: return run( node->left );
		default:
			fatal( RESULT_CODE_VALUE_UNDEFINED_ARITHMETIC, node, "Unexpected operation \"{}\"", *node->token );
		}
		break;

	case NodeID::AssignmentOp:
		switch ( node->token->id )
		{
		case TokenID::MinusAssign:
			{
				Value value = run( node->left );
				return value -= run( node->right );
			}

		case TokenID::PlusAssign:
			{
				Value value = run( node->left );
				return value += run( node->right );
			}

		case TokenID::DivideAssign:
			{
				Value value = run( node->left );
				return value /= run( node->right );
			}

		case TokenID::AsteriskAssign:
			{
				Value value = run( node->left );
				return value *= run( node->right );
			}

		case TokenID::AmpAssign:
			{
				Value value = run( node->left );
				return value &= run( node->right );
			}

		case TokenID::PipeAssign:
			{
				Value value = run( node->left );
				return value |= run( node->right );
			}

		case TokenID::HatAssign:
			{
				Value value = run( node->left );
				return value ^= run( node->right );
			}

		case TokenID::PercentAssign:
			{
				Value value = run( node->left );
				return value %= run( node->right );
			}

		default:
			break;
		}
		break;

	case NodeID::DeclFunc:
		run( node->left ) = node;
		break;

	case NodeID::FunctionArgs:
		break;

	case NodeID::FunctionCall:
		{
			chainedDotAccess = nullptr;

			if ( node->left->type == NodeID::IndexedFunction )
			{
				Node *indexed = node->left;
				i32 builtinIndex = indexed->value.get_as_i32( this, indexed );
				if ( builtinIndex < 0 || builtinIndex >= static_cast<i32>( BuiltinFunctionID::Total ) )
					fatal( RESULT_CODE_UNEXPECTED_VALUE, node, "Invalid indexed function." );

				const BuiltinFunction &builtin = BUILTIN_FUNCTIONS[ builtinIndex ];
				ReturnUse returnUse = builtin.returnUse;

				if ( returnUse == ReturnUse::MustAssign && node != directAssignmentTarget )
					fatal( RESULT_CODE_RETURN_VALUE_NOT_USED, node, "The return value of this call must be assigned to a variable." );

				Value receiver = run( indexed->left );
				Value &self = receiver.deref();

				scope_push( 0, &self, -1 );
				Value inbuiltReturn = builtin.func( this, self, node );
				scope_pop();

				inbuiltReturn.returnUse = returnUse;
				return inbuiltReturn;
			}

			Value ret = run( node->left );
			Value &call = ret.deref();

			if ( call.type == ValueType::Node )
			{
				if ( Node *funcNode = call.valueNode; funcNode )
				{
					if ( ( funcNode->right ? funcNode->right->children.size() : 0 ) != node->children.size() )
					{
						u64 wanted = ( funcNode->right ? funcNode->right->children.size() : 0 );
						fatal( RESULT_CODE_FUNCTION_ARG_COUNT, node, "Function wants {} args, but was given {} args.", wanted, node->children.size() );
					}

					scope_push( funcNode->value.get_as_i32( this, funcNode ), chainedDotAccess, funcNode->scope, funcNode );

					// -- setup arguments --
					for ( u64 argIdx = 0, argCount = node->children.size(); argIdx < argCount; ++argIdx )
					{
						Node *argNode = funcNode->right->children[ argIdx ];
						Value argValue = run( node->children[ argIdx ] );
						run( argNode ) = argValue;
					}

					// -- process the codeblock of the function --
					for ( auto child : funcNode->children )
					{
						Value value = run_statement( child );

						if ( hasReturn )
						{
							// check if the value will go out of scope with the return
							// it will have to pass-by-value
							if ( value.deref().scope == scope.size() )
								value.unfold();
							scope_pop();
							hasReturn = false;
							return value;
						}
					}

					scope_pop();
				}
			}
			else if ( call.type == ValueType::InbuiltFunc )
			{
				const BuiltinFunction &builtin = BUILTIN_FUNCTIONS[ call.valueInbuiltFunc ];
				ReturnUse returnUse = builtin.returnUse;

				if ( returnUse == ReturnUse::MustAssign && node != directAssignmentTarget )
					fatal( RESULT_CODE_RETURN_VALUE_NOT_USED, node, "The return value of this call must be assigned to a variable." );

				scope_push( 0, chainedDotAccess, -1 );
				Value inbuiltReturn = builtin.func( this, *scope.back().context, node );
				scope_pop();
				inbuiltReturn.returnUse = returnUse;
				return inbuiltReturn;
			}
			else
			{
				fatal( RESULT_CODE_NOT_CALLABLE, node, "Not callable \"{}\"", node->left->value.valueString );
			}
		}

	case NodeID::If:
		{
			if ( run( node->left ).get_as_bool( this, node ) )
			{
				return process_codeblock( this, node );
			}
			else if ( node->right )
			{
				return run( node->right );
			}
		}
		break;

	case NodeID::Import:
		{
			Node *id = node->left;
			const std::string &name = node->right->token->value.valueString;
			auto iter = builtInImports.find( name );
			if ( iter == builtInImports.end() )
				fatal( RESULT_CODE_INVALID_IMPORT, node, "Invalid Import \"{}\"", name );

			Value *target = scope[ 0 ].variables[ id->value.get_as_i32( this, id ) ];
			iter->second( *target );
		}
		break;

	case NodeID::Return:
		{
			Value value = node->left ? run( node->left ) : node->value;
			hasReturn = true;
			return value;
		}

	case NodeID::Print:
		{
			std::FILE *stream = ( node->value.type == ValueType::NumberI32 && node->value.valueI32 != 0 ) ? stderr : stdout;

			if ( node->children.empty() )
			{
				con::print( stream, "{}", run( node->left ) );
			}
			else
			{
				con::print( stream, "{}", build_string( this, node, node->left, node, false ) );
			}
		}
		break;

	case NodeID::Println:
		{
			std::FILE *stream = ( node->value.type == ValueType::NumberI32 && node->value.valueI32 != 0 ) ? stderr : stdout;

			if ( node->children.empty() )
			{
				if ( node->left )
					con::println( stream, "{}", run( node->left ) );
				else
					con::println( stream, "" );
			}
			else
			{
				con::println( stream, "{}", build_string( this, node, node->left, node, false ) );
			}
		}
		break;

	case NodeID::Assert:
		{
			if ( !run( node->left ).get_as_bool( this, node ) )
			{
				std::string temp;

				if ( node->right )
				{
					if ( node->children.empty() )
					{
						std::format_to( std::back_inserter( temp ), "{}\n", run( node->right ) );
					}
					else
					{
						std::format_to( std::back_inserter( temp ), "{}\n", build_string( this, node, node->right, node, true ) );
					}
				}

				fatal( RESULT_CODE_ASSERT_FAILED, node, "(ASSERT){}", temp );
			}
		}
		break;

	case NodeID::ForNumberRange:
		{
			scope_push( node->value.get_as_i32( this, node ), nullptr, node->scope, node );

			Value &v = get_local_value( node->left );
			Value &idx = *scope.back().variables[ 0 ];

			i64 start = run( node->right ).get_as_i64( this, node->right );
			i64 end = run( node->right->right ).get_as_i64( this, node->right->right );
			i64 dir = ( end - start );

			dir = ( dir < 0 ? -1 : ( dir > 0 ? 1 : 0 ) );

			Value ret;
			bool flagBreak = false;
			bool flagContinue = false;
			bool flagReturn = false;

			for ( i64 i = start; true; i += dir )
			{
				v = i;
				idx = i;

				breakable_codeblock( this, node, &flagBreak, &flagContinue, &flagReturn, &ret );

				if ( flagReturn )	break;
				if ( i == end )		break;
				if ( flagBreak )	break;
				if ( flagContinue )	continue;
			}

			scope_pop();
			if ( flagReturn )
				return ret;
		}
		break;

	case NodeID::ForOfIdentifier:
		{
			scope_push( node->value.get_as_i32( this, node ), nullptr, node->scope, node );

			Value &v = get_local_value( node->left );
			Value &idx = *scope.back().variables[ 0 ];
			Value identifier = run( node->right );
			Value &id = identifier.deref();

			Value ret;
			bool flagBreak = false;
			bool flagContinue = false;
			bool flagReturn = false;

			if ( id.type == ValueType::Arr )
			{
				i64 index = 0;

				for ( auto &entry : id.arr )
				{
					v = entry;
					idx = index;

					breakable_codeblock( this, node, &flagBreak, &flagContinue, &flagReturn, &ret );

					if ( flagReturn )	break;
					if ( flagBreak )	break;
					if ( flagContinue )	continue;

					index += 1;
				}
			}
			else if ( id.type == ValueType::Struct )
			{
				i64 index = 0;

				v.type = ValueType::Struct;
				Value &key = v.map[ "key"_k ];
				Value &value = v.map[ "value"_k ];

				for ( auto &entry : id.map )
				{
					key = entry.first.name;
					value = entry.second;
					idx = index;

					breakable_codeblock( this, node, &flagBreak, &flagContinue, &flagReturn, &ret );

					if ( flagReturn )	break;
					if ( flagBreak )	break;
					if ( flagContinue )	continue;

					index += 1;
				}
			}
			else
			{
				fatal( RESULT_CODE_VARIABLE_UNKNOWN, "Unexpected loop on variable type. {}", fail_at( node ) );
			}

			scope_pop();
			if ( flagReturn )
				return ret;
		}
		break;

	case NodeID::ForOfIdentifierRange:
		{
			scope_push( node->value.get_as_i32( this, node ), nullptr, node->scope, node );

			Value &v = get_local_value( node->left );
			Value &idx = *scope.back().variables[ 0 ];
			Value identifier = run( node->right );
			Value &id = identifier.deref();

			Node *startNode = node->right->right;
			Node *endNode = node->right->right->right;

			i64 start = run( startNode ).get_as_i64( this, startNode );
			i64 end = run( endNode ).get_as_i64( this, endNode );
			i64 dir = ( end - start );

			dir = ( dir < 0 ? -1 : ( dir > 0 ? 1 : 0 ) );

			Value ret;
			bool flagBreak = false;
			bool flagContinue = false;
			bool flagReturn = false;

			if ( id.type == ValueType::Arr )
			{
				for ( i64 i = start; true; i += dir )
				{
					if ( i < 0 || i >= static_cast<i64>( id.arr.size() ) )
					{
						fatal( RESULT_CODE_VARIABLE_UNKNOWN, "Loop index out of bounds. {}", fail_at( node ) );
					}

					v = id.arr[ i ];
					idx = i;

					breakable_codeblock( this, node, &flagBreak, &flagContinue, &flagReturn, &ret );

					if ( flagReturn )	break;
					if ( i == end )		break;
					if ( flagBreak )	break;
					if ( flagContinue )	continue;
				}
			}
			else
			{
				fatal( RESULT_CODE_VARIABLE_UNKNOWN, node, "Unexpected loop on variable type." );
			}

			scope_pop();
			if ( flagReturn )
				return ret;
		}
		break;

	case NodeID::ForOfIdentifierRangeCount:
		{
			scope_push( node->value.get_as_i32( this, node ), nullptr, node->scope, node );

			Value &v = get_local_value( node->left );
			Value &idx = *scope.back().variables[ 0 ];
			Value identifier = run( node->right );
			Value &id = identifier.deref();

			Node *startNode = node->right->right;
			Node *countNode = node->right->right->right;

			i64 start = run( startNode ).get_as_i64( this, startNode );
			i64 end = start + run( countNode ).get_as_i64( this, countNode );

			Value ret;
			bool flagBreak = false;
			bool flagContinue = false;
			bool flagReturn = false;

			if ( id.type == ValueType::Arr )
			{
				for ( i64 i = start; i < end; ++i )
				{
					if ( i < 0 || i >= static_cast<i64>( id.arr.size() ) )
					{
						fatal( RESULT_CODE_VARIABLE_UNKNOWN, "Loop index out of bounds. {}", fail_at( node ) );
					}

					v = id.arr[ i ];
					idx = i;

					breakable_codeblock( this, node, &flagBreak, &flagContinue, &flagReturn, &ret );

					if ( flagReturn )	break;
					if ( flagBreak )	break;
					if ( flagContinue )	continue;
				}
			}
			else
			{
				fatal( RESULT_CODE_VARIABLE_UNKNOWN, "Unexpected loop on variable type. {}", fail_at( node ) );
			}

			scope_pop();
			if ( flagReturn )
				return ret;
		}
		break;

	case NodeID::While:
		{
			if ( run( node->left ).get_as_bool( this, node->left ) )
			{
				scope_push( node->value.get_as_i32( this, node ), nullptr, node->scope, node );

				Value &idx = *scope.back().variables[ 0 ];
				Value ret;
				bool flagBreak = false;
				bool flagContinue = false;
				bool flagReturn = false;
				i32 index = 0;

				while ( true )
				{
					idx = index++;

					breakable_codeblock( this, node, &flagBreak, &flagContinue, &flagReturn, &ret );

					if ( flagReturn )	break;
					if ( flagBreak )	break;
					if ( !run( node->left ).get_as_bool( this, node->left ) )
						break;
					if ( flagContinue )	continue;
				}

				scope_pop();
				if ( flagReturn )
					return ret;
			}
		}
		break;

	case NodeID::Exit:
		exit( static_cast<i32>( run( node->left ).get_as_i64( this, node->left ) ) );

	case NodeID::Sleep:
		{
			f64 seconds = node->value.get_as_f64( this, node );

			for ( auto child : node->children )
				seconds += run( child->left ).get_as_f64( this, child->left ) * child->value.valueF64;

			if ( !std::isfinite( seconds ) || seconds < 0.0 )
				fatal( RESULT_CODE_UNEXPECTED_VALUE, node, "Sleep duration must be a finite non-negative number." );

			std::this_thread::sleep_for( std::chrono::duration<f64>( seconds ) );
		}
		break;

	default:
		break;
	}

	return Value();
}

Value *Interpreter::chain_access( Node *node, Value *value, bool create )
{
	if ( value->type == ValueType::Undefined )
	{
		if ( !create )
			return nullptr;
		*value = Value( ValueType::Struct );
	}

	const char *from = ( node->token && node->token->value.type == ValueType::StringLiteral )
		? node->token->value.valueString.c_str()
		: node->value.valueString.c_str();

	for ( auto &child : node->children )
	{
		Value &l = value->deref();

		auto subIter = l.map.find( child->value.valueString );

		if ( subIter == l.map.end() )
		{
			if ( !create )
				fatal( RESULT_CODE_VARIABLE_UNKNOWN, "\"{}\" is not a variable in \"{}\". {}", child->value.valueString, from, fail_at( child ) );
			Value &sub = l.map[ child->value.valueString ];
			if ( sub.type == ValueType::Undefined )
				sub = Value( ValueType::Struct );
			subIter = l.map.find( child->value.valueString );
		}
		else if ( create && subIter->second.type == ValueType::Undefined )
		{
			subIter->second = Value( ValueType::Struct );
		}

		chainedDotAccess = value;
		value = &subIter->second;
		from = child->value.valueString.c_str();
		value->scope = scope.size();
	}

	return value;
}

Value *Interpreter::get_value_if_exists( Node *node )
{
	if ( node->left )
	{
		Value value = run( node->left );
		return chain_access( node, &value );
	}

	return nullptr;
}

Value &Interpreter::get_value( Node *node )
{
	if ( node->value.valueString == "self" )
	{
		Value *chainedValue = chain_access( node, scope.back().context );
		if ( chainedValue )
			return *chainedValue;
		fatal( RESULT_CODE_VARIABLE_UNKNOWN, "Variable unknown \"self\" {}", fail_at( node ) );
	}

	if ( node->left )
	{
		Value value = run( node->left );
		Value *chainedValue = chain_access( node, &value );
		if ( chainedValue )
			return *chainedValue;
		fatal( RESULT_CODE_VARIABLE_UNKNOWN, "Variable unknown \"{}\" {}", node->left->value.valueString, fail_at( node->left ) );
	}

	fatal( RESULT_CODE_VARIABLE_UNKNOWN, "Variable unknown \"{}\" {}", node->value.valueString, fail_at( node ) );
}

Value &Interpreter::get_local_value( Node *node )
{
	i32 index = node->value.get_as_i32( this, node );

	for ( i32 i = static_cast<i32>( scope.size() ) - 1; i >= 0; --i )
	{
		if ( scope[ i ].depth == node->scope && index >= 0 && index < static_cast<i32>( scope[ i ].variables.size() ) )
			return *scope[ i ].variables[ index ];
	}

	fatal( RESULT_CODE_VARIABLE_UNKNOWN, "Local variable unknown \"{}\" {}", node->value.valueString, fail_at( node ) );
}

Value &Interpreter::get_or_create_value( Node *node )
{
	if ( node->value.valueString != "self" )
		fatal( RESULT_CODE_VARIABLE_UNKNOWN, "Variable unknown \"{}\" {}", node->value.valueString, fail_at( node ) );

	Value *value = scope.back().context;

	for ( auto &child : node->children )
	{
		value = &value->deref().map[ child->value.valueString ];
		if ( value->type == ValueType::Undefined )
			*value = Value( ValueType::Struct );
		value->scope = SCOPE_NONE;
	}

	if ( value == nullptr )
		fatal( RESULT_CODE_PRINT_FORMAT_UNEXPECTED, node, "Value failed to create." );

	return *value;
}

void Interpreter::cleanup()
{
	scope.clear();
	filenames.clear();
	builtInImports.clear();
	chainedDotAccess = nullptr;
	directAssignmentTarget = nullptr;
	hasReturn = false;
	valueArena.clear();
}

void Interpreter::scope_push( i32 variableCount, Value *newContext, i32 depth, const Node *node )
{
	scope.emplace_back();
	scope.back().node = node;
	scope.back().context = newContext;
	scope.back().depth = depth;

	// push all the locals needed for this scope
	std::vector<Value *> &variables = scope.back().variables;
	if ( variableCount < 0 )
		variableCount = 0;
	variables.reserve( variableCount );
	for ( i32 i = 0; i < variableCount; ++i )
	{
		Value *value = valueArena.create();
		if ( !value )
			fatal( RESULT_CODE_RAN_OUT_OF_MEMORY, "Ran out of memory for new values." );
		value->scope = static_cast<i32>( scope.size() );
		variables.push_back( value );
	}
}

void Interpreter::scope_pop()
{
	// pop all the locals used for this scope
	for ( auto &value : scope.back().variables )
		valueArena.destroy( value );

	scope.pop_back();
}

std::string Interpreter::fail_at( Node *node ) const
{
	return "(Line: " + std::to_string( node->token->line ) + ") (File: " + filenames[ node->token->file ] + ")";
}

void Interpreter::expect_arg( const char *name, Node *args, i32 expect )
{
	if ( args->children.size() != expect )
		fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "{} received incorrect arguments. Got {} expected {}.", name, args->children.size(), expect );
}