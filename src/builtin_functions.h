
#pragma once

#include <string>
#include <unordered_map>

#include "value.h"

struct BuiltinFunction
{
	const char *name;
	Value::InBuiltFunc func;
	ReturnUse returnUse;
};

extern const BuiltinFunction BUILTIN_FUNCTIONS[];
extern const std::unordered_map<std::string, BuiltinFunctionID> BUILTIN_FUNCTIONS_MAP;
