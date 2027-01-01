
#include <iostream>
#include <numbers>
#include <unordered_map>

#include "enums.h"
#include "ids.h"
#include "modules/ease_module.h"
#include "modules/net_module.h"
#include "modules/zlib_module.h"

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
	{ "EASE_LINEAR", { .token = TokenID::Number, .value = static_cast<i32>( EASE_LINEAR ) } },
	{ "EASE_IN_QUAD", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_QUAD ) } },
	{ "EASE_OUT_QUAD", { .token = TokenID::Number, .value = static_cast<i32>( EASE_OUT_QUAD ) } },
	{ "EASE_IN_OUT_QUAD", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_OUT_QUAD ) } },
	{ "EASE_IN_CUBIC", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_CUBIC ) } },
	{ "EASE_OUT_CUBIC", { .token = TokenID::Number, .value = static_cast<i32>( EASE_OUT_CUBIC ) } },
	{ "EASE_IN_OUT_CUBIC", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_OUT_CUBIC ) } },
	{ "EASE_IN_QUART", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_QUART ) } },
	{ "EASE_OUT_QUART", { .token = TokenID::Number, .value = static_cast<i32>( EASE_OUT_QUART ) } },
	{ "EASE_IN_OUT_QUART", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_OUT_QUART ) } },
	{ "EASE_IN_QUINT", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_QUINT ) } },
	{ "EASE_OUT_QUINT", { .token = TokenID::Number, .value = static_cast<i32>( EASE_OUT_QUINT ) } },
	{ "EASE_IN_OUT_QUINT", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_OUT_QUINT ) } },
	{ "EASE_IN_SINE", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_SINE ) } },
	{ "EASE_OUT_SINE", { .token = TokenID::Number, .value = static_cast<i32>( EASE_OUT_SINE ) } },
	{ "EASE_IN_OUT_SINE", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_OUT_SINE ) } },
	{ "EASE_IN_CIRC", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_CIRC ) } },
	{ "EASE_OUT_CIRC", { .token = TokenID::Number, .value = static_cast<i32>( EASE_OUT_CIRC ) } },
	{ "EASE_IN_OUT_CIRC", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_OUT_CIRC ) } },
	{ "EASE_IN_EXPO", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_EXPO ) } },
	{ "EASE_OUT_EXPO", { .token = TokenID::Number, .value = static_cast<i32>( EASE_OUT_EXPO ) } },
	{ "EASE_IN_OUT_EXPO", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_OUT_EXPO ) } },
	{ "EASE_IN_ELASTIC", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_ELASTIC ) } },
	{ "EASE_OUT_ELASTIC", { .token = TokenID::Number, .value = static_cast<i32>( EASE_OUT_ELASTIC ) } },
	{ "EASE_IN_OUT_ELASTIC", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_OUT_ELASTIC ) } },
	{ "EASE_IN_BACK", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_BACK ) } },
	{ "EASE_OUT_BACK", { .token = TokenID::Number, .value = static_cast<i32>( EASE_OUT_BACK ) } },
	{ "EASE_IN_OUT_BACK", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_OUT_BACK ) } },
	{ "EASE_IN_BOUNCE", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_BOUNCE ) } },
	{ "EASE_OUT_BOUNCE", { .token = TokenID::Number, .value = static_cast<i32>( EASE_OUT_BOUNCE ) } },
	{ "EASE_IN_OUT_BOUNCE", { .token = TokenID::Number, .value = static_cast<i32>( EASE_IN_OUT_BOUNCE ) } },
	{ "ZLIB_OK", { .token = TokenID::Number, .value = static_cast<i32>( zlib::ZLIB_OK ) } },
	{ "ZLIB_STREAM_END", { .token = TokenID::Number, .value = static_cast<i32>( zlib::ZLIB_STREAM_END ) } },
	{ "ZLIB_NEED_DICT", { .token = TokenID::Number, .value = static_cast<i32>( zlib::ZLIB_NEED_DICT ) } },
	{ "ZLIB_STREAM_ERROR", { .token = TokenID::Number, .value = static_cast<i32>( zlib::ZLIB_STREAM_ERROR ) } },
	{ "ZLIB_DATA_ERROR", { .token = TokenID::Number, .value = static_cast<i32>( zlib::ZLIB_DATA_ERROR ) } },
	{ "ZLIB_MEM_ERROR", { .token = TokenID::Number, .value = static_cast<i32>( zlib::ZLIB_MEM_ERROR ) } },
	{ "ZLIB_BUF_ERROR", { .token = TokenID::Number, .value = static_cast<i32>( zlib::ZLIB_BUF_ERROR ) } },
	{ "ZLIB_VERSION_ERROR", { .token = TokenID::Number, .value = static_cast<i32>( zlib::ZLIB_VERSION_ERROR ) } },
	{ "ZLIB_INPUT_ERROR", { .token = TokenID::Number, .value = static_cast<i32>( zlib::ZLIB_INPUT_ERROR ) } },
	{ "ZLIB_UNKNOWN", { .token = TokenID::Number, .value = static_cast<i32>( zlib::ZLIB_UNKNOWN ) } },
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