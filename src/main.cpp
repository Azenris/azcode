
#include <iostream>
#include <fstream>
#include <string>
#include <cassert>

#include "console.h"
#include "types.h"
#include "value.h"
#include "token.h"
#include "lexer.h"
#include "parser.h"
#include "interpreter.h"
#include "result_code.h"

i32 main( i32 argc, char *argv[] )
{
	if ( argc < 2 )
	{
		con::println( stderr, "Missing file to run." );
		return RESULT_CODE_NO_FILE_INPUT_TO_PROCESS;
	}

	std::string filename = argv[ 1 ];
	std::string data;

	{
		std::ifstream file( filename );

		if ( !file.is_open() )
		{
			con::println( stderr, "Unable to open file: {}", filename );
			return RESULT_CODE_FAILED_TO_OPEN_INPUT_FILE;
		}

		data = std::string( ( std::istreambuf_iterator<char>( file ) ), std::istreambuf_iterator<char>() );
	}

	Lexer lexer;
	Parser parser;
	Interpreter interpreter;

	interpreter.set_args( argc - 1, &argv[ 1 ] );

	lexer.run( filename, std::move( data ) );
	parser.run( std::move( lexer.tokens ) );
	i32 ret = interpreter.run( std::move( lexer.filenames ), parser.root ).valueI32;

	lexer.cleanup();
	parser.cleanup();
	interpreter.cleanup();

	if ( ret != 0 )
		con::println( stderr, "ReturnCode ( {} ).", ret );

	return ret;
}

// -- Unity Build --
#include "value.cpp"
#include "builtin_functions.cpp"
#include "token.cpp"
#include "enums.cpp"
#include "lexer.cpp"
#include "parser.cpp"
#include "interpreter.cpp"
#include "modules/os_module.cpp"
#include "modules/net_module.cpp"
#include "modules/math_module.cpp"
#include "modules/hash_digest.cpp"
#include "modules/hash_module.cpp"
#include "modules/base64_module.cpp"
#include "modules/zlib_module.cpp"
#include "modules/random_module.cpp"
#include "modules/ease_module.cpp"
#include "modules/reflect_module.cpp"
#include "modules/azcode_module.cpp"
