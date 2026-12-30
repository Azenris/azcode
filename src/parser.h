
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

	std::vector<Token> tokens;
	Token *token;
	i32 tokenIndex;
	Node *root;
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