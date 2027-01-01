
#pragma once

#include <vector>

#include "lexer.h"
#include "result_code.h"
#include "token.h"
#include "node.h"
#include "arena.h"

struct ParserScope
{
	Node *node;
	bool functionBLock;
	std::unordered_map<std::string, i32> variables;
	std::unordered_map<std::string, Value> enums;
};

enum class IdentifierType
{
	Unknown,
	Global,
	Local,
	StructMember,
};

struct Parser
{
	std::vector<Token> tokens;
	Token *token = nullptr;
	i32 tokenIndex = 0;
	PagedArena<Node> nodeArena;
	Node *root = nullptr;
	std::vector<ParserScope> scope;

	Parser() = default;
	Parser( const Parser & ) = delete;
	Parser & operator = ( const Parser & ) = delete;

	~Parser()
	{
		cleanup();
	}

	void run( std::vector<Token> tokens );
	void cleanup();
};

struct Arg
{
	Node **args;

	inline Arg( Node **children )
		: args( children )
	{
	}

	inline Node *next()
	{
		Node *ret = *args;
		args++;
		return ret;
	}

	inline operator Node * () const
	{
		return *args;
	}
};