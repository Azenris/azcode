
#pragma once

#include <array>

#include "types.h"

namespace hash_digest
{
	using Digest20 = std::array<u8, 20>;
	using Digest28 = std::array<u8, 28>;
	using Digest32 = std::array<u8, 32>;
	using Digest48 = std::array<u8, 48>;
	using Digest64 = std::array<u8, 64>;

	[[nodiscard]] Digest20 sha1( const u8 *data, u64 size );
	[[nodiscard]] Digest28 sha224( const u8 *data, u64 size );
	[[nodiscard]] Digest32 sha256( const u8 *data, u64 size );
	[[nodiscard]] Digest48 sha384( const u8 *data, u64 size );
	[[nodiscard]] Digest64 sha512( const u8 *data, u64 size );
	[[nodiscard]] Digest20 ripemd160( const u8 *data, u64 size );

	[[nodiscard]] bool sha_extensions_available();

	struct Sha256Stream
	{
		u32 state[ 8 ] = {};
		u8 buffer[ 64 ] = {};
		u64 totalSize = 0;
		u64 buffered = 0;
		bool useHardware = false;

		Sha256Stream();
		void update( const u8 *data, u64 size );
		[[nodiscard]] Digest32 finish();
	};
}
