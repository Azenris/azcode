
#pragma once

struct EnumType
{
	TokenID token;
	Value value;
};

[[nodiscard]] const EnumType *get_enum( const char *name );
[[nodiscard]] const EnumType *get_enum( const std::string &name );