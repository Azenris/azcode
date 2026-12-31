
#include <format>
#include <string>

#include "reflect_module.h"
#include "interpreter.h"

static i32 reflect_caller_scope_index( const Interpreter *interpreter )
{
	i32 index = static_cast<i32>( interpreter->scope.size() ) - 2;
	return index < 0 ? 0 : index;
}

static const Scope &reflect_caller_scope( const Interpreter *interpreter )
{
	return interpreter->scope[ reflect_caller_scope_index( interpreter ) ];
}

static u64 reflect_variable_name_count( const Scope &scope )
{
	return scope.node ? scope.node->variableNames.size() : 0;
}

static const std::string &reflect_variable_name( const Scope &scope, u64 index )
{
	return scope.node->variableNames[ index ];
}

static bool reflect_variable_active( const Scope &scope, u64 index )
{
	if ( index >= scope.variables.size() || index >= reflect_variable_name_count( scope ) )
		return false;
	if ( !scope.variables[ index ] )
		return false;
	return !reflect_variable_name( scope, index ).empty();
}

static i64 reflect_count_variables( const Scope &scope )
{
	i64 count = 0;
	for ( u64 i = 0; i < scope.variables.size(); ++i )
		if ( reflect_variable_active( scope, i ) )
			++count;
	return count;
}

static Value reflect_name_list( const Scope &scope )
{
	Value names( ValueType::Arr );
	for ( u64 i = 0; i < scope.variables.size(); ++i )
		if ( reflect_variable_active( scope, i ) )
			names.arr.push_back( reflect_variable_name( scope, i ) );
	return names;
}

static Value reflect_variable_details( const Scope &scope, const char *scopeName )
{
	Value variables( ValueType::Arr );
	for ( u64 i = 0; i < scope.variables.size(); ++i )
	{
		if ( !reflect_variable_active( scope, i ) )
			continue;

		const Value &value = scope.variables[ i ]->deref();

		Value detail( ValueType::Struct );
		detail.map[ "name"_k ] = reflect_variable_name( scope, i );
		detail.map[ "scope"_k ] = scopeName;
		detail.map[ "type"_k ] = std::format( "ValueType::{}", value.type );
		detail.map[ "value"_k ] = value;
		variables.arr.push_back( detail );
	}
	return variables;
}

static const Value *reflect_find_variable( const Interpreter *interpreter, const std::string &name )
{
	for ( i32 scopeIndex = reflect_caller_scope_index( interpreter ); scopeIndex >= 0; --scopeIndex )
	{
		const Scope &scope = interpreter->scope[ scopeIndex ];
		for ( u64 i = 0; i < reflect_variable_name_count( scope ) && i < scope.variables.size(); ++i )
		{
			if ( reflect_variable_name( scope, i ) != name )
				continue;
			if ( !scope.variables[ i ] )
				return nullptr;
			return scope.variables[ i ];
		}
	}
	return nullptr;
}

Value BuiltInNode_Reflect_GlobalCount( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "global_count", args, 0 );
	if ( interpreter->scope.empty() )
		return static_cast<i64>( 0 );
	return reflect_count_variables( interpreter->scope[ 0 ] );
}

Value BuiltInNode_Reflect_LocalCount( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "local_count", args, 0 );
	if ( interpreter->scope.empty() )
		return static_cast<i64>( 0 );
	return reflect_count_variables( reflect_caller_scope( interpreter ) );
}

Value BuiltInNode_Reflect_GlobalNames( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "global_names", args, 0 );
	if ( interpreter->scope.empty() )
		return Value( ValueType::Arr );
	return reflect_name_list( interpreter->scope[ 0 ] );
}

Value BuiltInNode_Reflect_LocalNames( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "local_names", args, 0 );
	if ( interpreter->scope.empty() )
		return Value( ValueType::Arr );
	return reflect_name_list( reflect_caller_scope( interpreter ) );
}

Value BuiltInNode_Reflect_GlobalVariables( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "global_variables", args, 0 );
	if ( interpreter->scope.empty() )
		return Value( ValueType::Arr );
	return reflect_variable_details( interpreter->scope[ 0 ], "Global" );
}

Value BuiltInNode_Reflect_LocalVariables( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "local_variables", args, 0 );
	if ( interpreter->scope.empty() )
		return Value( ValueType::Arr );
	return reflect_variable_details( reflect_caller_scope( interpreter ), "Local (CurrentScope)" );
}

Value BuiltInNode_Reflect_VariableType( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "variable_type", args, 1 );
	Arg arg = &args->children[ 0 ];
	std::string name = interpreter->run( arg ).get_as_string( interpreter, arg );

	const Value *value = reflect_find_variable( interpreter, name );
	if ( !value )
		return std::string();

	return std::format( "ValueType::{}", value->deref().type );
}

Value BuiltInNode_Reflect_DeleteGlobal( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "delete_global", args, 1 );
	Arg arg = &args->children[ 0 ];
	std::string name = interpreter->run( arg ).get_as_string( interpreter, arg );

	if ( interpreter->scope.empty() )
		return false;

	Scope &globals = interpreter->scope[ 0 ];
	for ( u64 i = 0; i < reflect_variable_name_count( globals ) && i < globals.variables.size(); ++i )
	{
		if ( reflect_variable_name( globals, i ) != name )
			continue;
		if ( !globals.variables[ i ] )
			return false;
		interpreter->valueArena.destroy( globals.variables[ i ] );
		globals.variables[ i ] = nullptr;
		return true;
	}

	return false;
}
