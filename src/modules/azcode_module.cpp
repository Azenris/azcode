#include <chrono>
#include <cstdio>
#include <ctime>
#include <format>
#include <string>

#include "azcode_module.h"
#include "console.h"
#include "interpreter.h"

#ifndef AZCODE_VERSION
#define AZCODE_VERSION "0.0.0"
#endif

namespace
{
	struct AzcodeStartTime
	{
		std::chrono::system_clock::time_point wall;
		std::chrono::steady_clock::time_point monotonic;
	};

	const AzcodeStartTime AZCODE_START_TIME
	{
		std::chrono::system_clock::now(),
		std::chrono::steady_clock::now(),
	};

	constexpr const char *AZCODE_LICENSE_TEXT = R"AZCODE(azcode
The MIT License (MIT)

Copyright (c) 2025 Azenris

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

================================================================================
Third-party licenses
================================================================================

zlib
The zlib License

Copyright (C) 1995-2024 Jean-loup Gailly and Mark Adler

This software is provided 'as-is', without any express or implied
warranty.  In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
   claim that you wrote the original software. If you use this software
   in a product, an acknowledgment in the product documentation would be
   appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
   misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.

Jean-loup Gailly        Mark Adler

--------------------------------------------------------------------------------
Random number generation (splitmix64, xoshiro256**, xoshiro256+)

splitmix64: Written in 2015 by Sebastiano Vigna (vigna@acm.org)
xoshiro256** and xoshiro256+: Written in 2018 by David Blackman and
Sebastiano Vigna (vigna@acm.org)

To the extent possible under law, the authors have dedicated all copyright
and related and neighboring rights to this software to the public domain
worldwide.

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR
IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
)AZCODE";

	[[nodiscard]] std::time_t azcode_start_time_t()
	{
		return std::chrono::system_clock::to_time_t( AZCODE_START_TIME.wall );
	}

	[[nodiscard]] std::tm azcode_local_time( std::time_t time )
	{
		std::tm localTime{};

#ifdef _WIN32
		localtime_s( &localTime, &time );
#else
		localtime_r( &time, &localTime );
#endif

		return localTime;
	}

	[[nodiscard]] std::string azcode_format_started()
	{
		const std::tm local = azcode_local_time( azcode_start_time_t() );
		return std::format(
			"{:04}-{:02}-{:02} {:02}:{:02}:{:02}",
			local.tm_year + 1900,
			local.tm_mon + 1,
			local.tm_mday,
			local.tm_hour,
			local.tm_min,
			local.tm_sec );
	}

	[[nodiscard]] std::string azcode_format_runtime()
	{
		const auto elapsed = std::chrono::steady_clock::now() - AZCODE_START_TIME.monotonic;
		i64 totalSeconds = std::chrono::duration_cast<std::chrono::seconds>( elapsed ).count();
		if ( totalSeconds < 0 )
			totalSeconds = 0;

		const i64 days = totalSeconds / 86400;
		const i64 hours = ( totalSeconds % 86400 ) / 3600;
		const i64 minutes = ( totalSeconds % 3600 ) / 60;
		const i64 seconds = totalSeconds % 60;

		return std::format( "{}d {}h {}m {}s", days, hours, minutes, seconds );
	}

	[[nodiscard]] Value azcode_print( Interpreter *interpreter, Node *args, const char *name, const std::string &text )
	{
		interpreter->expect_arg( name, args, 0 );
		con::println( stdout, "{}", text );
		return 0;
	}
}

Value BuiltInNode_Struct_AZCODE_Version( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "version", args, 0 );
	return std::string( AZCODE_VERSION );
}

Value BuiltInNode_Struct_AZCODE_PrintVersion( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	return azcode_print( interpreter, args, "print_version", AZCODE_VERSION );
}

Value BuiltInNode_Struct_AZCODE_License( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "license", args, 0 );
	return std::string( AZCODE_LICENSE_TEXT );
}

Value BuiltInNode_Struct_AZCODE_PrintLicense( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	return azcode_print( interpreter, args, "print_license", AZCODE_LICENSE_TEXT );
}

Value BuiltInNode_Struct_AZCODE_Started( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "started", args, 0 );
	return azcode_format_started();
}

Value BuiltInNode_Struct_AZCODE_PrintStarted( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	return azcode_print( interpreter, args, "print_started", azcode_format_started() );
}

Value BuiltInNode_Struct_AZCODE_Runtime( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "runtime", args, 0 );
	return azcode_format_runtime();
}

Value BuiltInNode_Struct_AZCODE_PrintRuntime( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	return azcode_print( interpreter, args, "print_runtime", azcode_format_runtime() );
}
