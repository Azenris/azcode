
#pragma once

#include <string>
#include <vector>

#include "types.h"
#include "console.h"

struct Lexer
{
	std::vector<Token> tokens;
	const char *txt = nullptr;
	std::string str;
	i32 line = 0;
	i32 file = 0;
	std::vector<std::string> filenames;

	Lexer() = default;
	Lexer( const Lexer & ) = delete;
	Lexer & operator = ( const Lexer & ) = delete;

	~Lexer()
	{
		cleanup();
	}

	void run( std::string filename, std::string data );
	void cleanup();
};