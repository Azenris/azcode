#pragma once

#include <cstdio>
#include <format>
#include <string>
#include <utility>

namespace con
{
	template <typename... Args>
	void print( std::FILE *stream, std::format_string<Args...> format, Args&&... args )
	{
		const std::string text = std::vformat( format.get(), std::make_format_args( args... ) );
		std::fwrite( text.data(), sizeof( char ), text.size(), stream );
	}

	template <typename... Args>
	void print( std::format_string<Args...> format, Args&&... args )
	{
		con::print( stdout, format, std::forward<Args>( args )... );
	}

	template <typename... Args>
	void println( std::FILE *stream, std::format_string<Args...> format, Args&&... args )
	{
		con::print( stream, format, std::forward<Args>( args )... );
		std::fputc( '\n', stream );
	}

	template <typename... Args>
	void println( std::format_string<Args...> format, Args&&... args )
	{
		con::println( stdout, format, std::forward<Args>( args )... );
	}
}