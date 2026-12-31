
#pragma once

#include <vector>
#include <unordered_map>
#include <functional>

#include "console.h"
#include "platform.h"
#include "parser.h"
#include "value.h"
#include "arena.h"

struct Scope
{
	std::vector<Value *> variables;
	const Node *node = nullptr;
	Value *context = nullptr;
	i32 depth = -1;
};

struct Interpreter
{
	PagedArena<Value> valueArena;
	std::vector<Scope> scope;
	Value *chainedDotAccess = nullptr;
	std::vector<std::string> filenames;
	std::unordered_map<StringKey, std::function<void( Value & )>, StringKeyHasher> builtInImports;
	std::vector<std::string> programArgs;
	Node *directAssignmentTarget = nullptr;
	bool hasReturn = false;

	Interpreter() = default;
	Interpreter( const Interpreter & ) = delete;
	Interpreter & operator = ( const Interpreter & ) = delete;

	~Interpreter()
	{
		cleanup();
	}

	void set_args( i32 argc, char *argv[] );
	Value run( std::vector<std::string> files, Node *node );
	Value run( Node *node );
	Value run_statement( Node *node );
	Value run_assignment_value( Node *node );
	[[nodiscard]] Value *chain_access( Node *node, Value *value, bool create = false );
	[[nodiscard]] Value *get_value_if_exists( Node *node );
	Value &get_value( Node *node );
	Value &get_local_value( Node *node );
	Value &get_or_create_value( Node *node );

	void cleanup();

	void scope_push( i32 variableCount = 0, Value *newContext = nullptr, i32 depth = -1, const Node *node = nullptr );
	void scope_pop();

	void expect_arg( const char *name, Node *args, i32 expect );
	[[nodiscard]] std::string fail_at( Node *node ) const;

	[[noreturn]] void fatal( RESULT_CODE resultCode, const char *message ) const
	{
		con::println( stderr, "[Interpreter] {}", message );
		exit( resultCode );
	}

	template <typename... T>
	[[noreturn]] void fatal( RESULT_CODE resultCode, std::format_string<T...> fmt, T&&... args ) const
	{
		con::println( stderr, "[Interpreter] {}", std::format( fmt, std::forward<T>( args )...) );
		exit( resultCode );
	}

	[[noreturn]] void fatal( RESULT_CODE resultCode, Node *node, const char *message ) const
	{
		con::println( stderr, "[Interpreter] {} {}", message, fail_at( node ) );
		exit( resultCode );
	}

	template <typename... T>
	[[noreturn]] void fatal( RESULT_CODE resultCode, Node *node, std::format_string<T...> fmt, T&&... args ) const
	{
		con::println( stderr, "[Interpreter] {} {}", std::format( fmt, std::forward<T>( args )...), fail_at( node ) );
		exit( resultCode );
	}
};