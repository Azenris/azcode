
#include <iostream>
#include <numbers>
#include <unordered_map>

#include "enums.h"
#include "ids.h"
#include "net_module.h"

static std::unordered_map<std::string, EnumType> EnumsMap =
{
	{ "INVALID_SOCKET",
		{
			.token = TokenID::Number,
			.value = { -1 },
		},
	},
	{ "M_E",
		{
			.token = TokenID::Number,
			.value = { std::numbers::e_v<f64> },
		},
	},
	{ "M_PI",
		{
			.token = TokenID::Number,
			.value = { std::numbers::pi_v<f64> },
		},
	},
	{ "M_TAU",
		{
			.token = TokenID::Number,
			.value = { 2.0 * std::numbers::pi_v<f64> },
		},
	},
	{ "M_SQRT2",
		{
			.token = TokenID::Number,
			.value = { std::numbers::sqrt2_v<f64> },
		},
	},
	{ "FILE_MODE_APP",
		{
			.token = TokenID::Number,
			.value = std::ios::app,
		},
	},
	{ "FILE_MODE_BINARY",
		{
			.token = TokenID::Number,
			.value = std::ios::binary,
		},
	},
	{ "FILE_MODE_IN",
		{
			.token = TokenID::Number,
			.value = std::ios::in,
		},
	},
	{ "FILE_MODE_OUT",
		{
			.token = TokenID::Number,
			.value = std::ios::out,
		},
	},
	{ "FILE_MODE_TRUNC",
		{
			.token = TokenID::Number,
			.value = std::ios::trunc,
		},
	},
	{ "FILE_MODE_ATE",
		{
			.token = TokenID::Number,
			.value = std::ios::ate,
		},
	},
	{ "FILE_MODE_NOREPLACE",
		{
			.token = TokenID::Number,
			.value = std::ios::noreplace,
		},
	},
	{ "DIRECTORY_ENTRY_REGULAR_FILE",
		{
			.token = TokenID::Number,
			.value = static_cast<i32>( DirectoryEntryType::RegularFile ),
		},
	},
	{ "DIRECTORY_ENTRY_DIRECTORY",
		{
			.token = TokenID::Number,
			.value = static_cast<i32>( DirectoryEntryType::Directory ),
		},
	},
	{ "DIRECTORY_ENTRY_SYMLINK",
		{
			.token = TokenID::Number,
			.value = static_cast<i32>( DirectoryEntryType::Symlink ),
		},
	},
	{ "DIRECTORY_ENTRY_BLOCK",
		{
			.token = TokenID::Number,
			.value = static_cast<i32>( DirectoryEntryType::Block ),
		},
	},
	{ "DIRECTORY_ENTRY_CHARACTER",
		{
			.token = TokenID::Number,
			.value = static_cast<i32>( DirectoryEntryType::Character ),
		},
	},
	{ "DIRECTORY_ENTRY_FIFO",
		{
			.token = TokenID::Number,
			.value = static_cast<i32>( DirectoryEntryType::Fifo ),
		},
	},
	{ "DIRECTORY_ENTRY_SOCKET",
		{
			.token = TokenID::Number,
			.value = static_cast<i32>( DirectoryEntryType::Socket ),
		},
	},
	{ "DIRECTORY_ENTRY_UNKNOWN",
		{
			.token = TokenID::Number,
			.value = static_cast<i32>( DirectoryEntryType::Unknown ),
		},
	},
};

const EnumType *get_enum( const char *name )
{
	auto iter = EnumsMap.find( name );
	if ( iter != EnumsMap.end() )
		return &iter->second;
	return nullptr;
}

const EnumType *get_enum( const std::string &name )
{
	auto iter = EnumsMap.find( name );
	if ( iter != EnumsMap.end() )
		return &iter->second;
	return nullptr;
}