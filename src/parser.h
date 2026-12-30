
#pragma once

#include <vector>

#include "lexer.h"
#include "result_code.h"
#include "token.h"
#include "node.h"

struct ParserScope
{
	Node *node;
	bool functionBLock;
	std::unordered_map<std::string, i32> variables;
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
	void run( std::vector<Token> tokens );
	void cleanup();
	~Parser()
	{
		cleanup();
	}

	Parser() = default;
	Parser( const Parser & ) = delete;
	Parser & operator = ( const Parser & ) = delete;

	std::vector<Token> tokens;
	Token *token = nullptr;
	i32 tokenIndex = 0;
	Node *root = nullptr;
	std::vector<ParserScope> scope;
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