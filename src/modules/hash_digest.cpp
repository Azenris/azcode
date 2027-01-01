
#include <cstring>

#include "hash_digest.h"

#if ( defined( _M_X64 ) || defined( _M_IX86 ) || defined( __x86_64__ ) || defined( __i386__ ) ) && ( defined( _MSC_VER ) || defined( __clang__ ) || defined( __GNUC__ ) )
	#define HASH_DIGEST_X86 1
	#include <immintrin.h>
	#if defined( __clang__ ) || defined( __GNUC__ )
		#include <cpuid.h>
		#define HASH_DIGEST_TARGET_SHA __attribute__( ( target( "sha,sse4.1,ssse3,sse2" ) ) )
	#else
		#include <intrin.h>
		#define HASH_DIGEST_TARGET_SHA
	#endif
#else
	#define HASH_DIGEST_X86 0
	#define HASH_DIGEST_TARGET_SHA
#endif

namespace hash_digest
{
	namespace
	{
		[[nodiscard]] inline u32 rotl32( u32 value, i32 count )
		{
			return ( value << count ) | ( value >> ( 32 - count ) );
		}

		[[nodiscard]] inline u32 rotr32( u32 value, i32 count )
		{
			return ( value >> count ) | ( value << ( 32 - count ) );
		}

		[[nodiscard]] inline u64 rotr64( u64 value, i32 count )
		{
			return ( value >> count ) | ( value << ( 64 - count ) );
		}

		[[nodiscard]] inline u32 load_be32( const u8 *data )
		{
			return ( static_cast<u32>( data[ 0 ] ) << 24 ) |
				( static_cast<u32>( data[ 1 ] ) << 16 ) |
				( static_cast<u32>( data[ 2 ] ) << 8 ) |
				static_cast<u32>( data[ 3 ] );
		}

		inline void store_be32( u8 *data, u32 value )
		{
			data[ 0 ] = static_cast<u8>( ( value >> 24 ) & 0xFF );
			data[ 1 ] = static_cast<u8>( ( value >> 16 ) & 0xFF );
			data[ 2 ] = static_cast<u8>( ( value >> 8 ) & 0xFF );
			data[ 3 ] = static_cast<u8>( value & 0xFF );
		}

		[[nodiscard]] inline u64 load_be64( const u8 *data )
		{
			return ( static_cast<u64>( data[ 0 ] ) << 56 ) |
				( static_cast<u64>( data[ 1 ] ) << 48 ) |
				( static_cast<u64>( data[ 2 ] ) << 40 ) |
				( static_cast<u64>( data[ 3 ] ) << 32 ) |
				( static_cast<u64>( data[ 4 ] ) << 24 ) |
				( static_cast<u64>( data[ 5 ] ) << 16 ) |
				( static_cast<u64>( data[ 6 ] ) << 8 ) |
				static_cast<u64>( data[ 7 ] );
		}

		inline void store_be64( u8 *data, u64 value )
		{
			data[ 0 ] = static_cast<u8>( ( value >> 56 ) & 0xFF );
			data[ 1 ] = static_cast<u8>( ( value >> 48 ) & 0xFF );
			data[ 2 ] = static_cast<u8>( ( value >> 40 ) & 0xFF );
			data[ 3 ] = static_cast<u8>( ( value >> 32 ) & 0xFF );
			data[ 4 ] = static_cast<u8>( ( value >> 24 ) & 0xFF );
			data[ 5 ] = static_cast<u8>( ( value >> 16 ) & 0xFF );
			data[ 6 ] = static_cast<u8>( ( value >> 8 ) & 0xFF );
			data[ 7 ] = static_cast<u8>( value & 0xFF );
		}

		[[nodiscard]] inline u32 load_le32( const u8 *data )
		{
			return static_cast<u32>( data[ 0 ] ) |
				( static_cast<u32>( data[ 1 ] ) << 8 ) |
				( static_cast<u32>( data[ 2 ] ) << 16 ) |
				( static_cast<u32>( data[ 3 ] ) << 24 );
		}

		inline void store_le32( u8 *data, u32 value )
		{
			data[ 0 ] = static_cast<u8>( value & 0xFF );
			data[ 1 ] = static_cast<u8>( ( value >> 8 ) & 0xFF );
			data[ 2 ] = static_cast<u8>( ( value >> 16 ) & 0xFF );
			data[ 3 ] = static_cast<u8>( ( value >> 24 ) & 0xFF );
		}

		inline void store_le64( u8 *data, u64 value )
		{
			data[ 0 ] = static_cast<u8>( value & 0xFF );
			data[ 1 ] = static_cast<u8>( ( value >> 8 ) & 0xFF );
			data[ 2 ] = static_cast<u8>( ( value >> 16 ) & 0xFF );
			data[ 3 ] = static_cast<u8>( ( value >> 24 ) & 0xFF );
			data[ 4 ] = static_cast<u8>( ( value >> 32 ) & 0xFF );
			data[ 5 ] = static_cast<u8>( ( value >> 40 ) & 0xFF );
			data[ 6 ] = static_cast<u8>( ( value >> 48 ) & 0xFF );
			data[ 7 ] = static_cast<u8>( ( value >> 56 ) & 0xFF );
		}

		// -- SHA-1 --

		void sha1_compress_block_sw( u32 state[ 5 ], const u8 *data )
		{
			u32 words[ 80 ];

			for ( i32 i = 0; i < 16; ++i )
				words[ i ] = load_be32( data + i * 4 );

			for ( i32 i = 16; i < 80; ++i )
				words[ i ] = rotl32( words[ i - 3 ] ^ words[ i - 8 ] ^ words[ i - 14 ] ^ words[ i - 16 ], 1 );

			u32 a = state[ 0 ];
			u32 b = state[ 1 ];
			u32 c = state[ 2 ];
			u32 d = state[ 3 ];
			u32 e = state[ 4 ];

			for ( i32 i = 0; i < 80; ++i )
			{
				u32 function;
				u32 constant;

				if ( i < 20 )
				{
					function = ( b & c ) | ( ~b & d );
					constant = 0x5a827999;
				}
				else if ( i < 40 )
				{
					function = b ^ c ^ d;
					constant = 0x6ed9eba1;
				}
				else if ( i < 60 )
				{
					function = ( b & c ) | ( b & d ) | ( c & d );
					constant = 0x8f1bbcdc;
				}
				else
				{
					function = b ^ c ^ d;
					constant = 0xca62c1d6;
				}

				u32 temp = rotl32( a, 5 ) + function + e + constant + words[ i ];
				e = d;
				d = c;
				c = rotl32( b, 30 );
				b = a;
				a = temp;
			}

			state[ 0 ] += a;
			state[ 1 ] += b;
			state[ 2 ] += c;
			state[ 3 ] += d;
			state[ 4 ] += e;
		}

#if HASH_DIGEST_X86
		HASH_DIGEST_TARGET_SHA
		void sha1_compress_blocks_hw( u32 state[ 5 ], const u8 *data, u64 blockCount )
		{
			__m128i ABCD, ABCD_SAVE, E0, E0_SAVE, E1;
			__m128i MSG0, MSG1, MSG2, MSG3;
			const __m128i MASK = _mm_set_epi64x( 0x0001020304050607LL, 0x08090a0b0c0d0e0fLL );

			ABCD = _mm_loadu_si128( reinterpret_cast<const __m128i *>( state ) );
			E0 = _mm_set_epi32( static_cast<i32>( state[ 4 ] ), 0, 0, 0 );
			ABCD = _mm_shuffle_epi32( ABCD, 0x1B );

			while ( blockCount > 0 )
			{
				ABCD_SAVE = ABCD;
				E0_SAVE = E0;

				// Rounds 0-3
				MSG0 = _mm_loadu_si128( reinterpret_cast<const __m128i *>( data + 0 ) );
				MSG0 = _mm_shuffle_epi8( MSG0, MASK );
				E0 = _mm_add_epi32( E0, MSG0 );
				E1 = ABCD;
				ABCD = _mm_sha1rnds4_epu32( ABCD, E0, 0 );

				// Rounds 4-7
				MSG1 = _mm_loadu_si128( reinterpret_cast<const __m128i *>( data + 16 ) );
				MSG1 = _mm_shuffle_epi8( MSG1, MASK );
				E1 = _mm_sha1nexte_epu32( E1, MSG1 );
				E0 = ABCD;
				ABCD = _mm_sha1rnds4_epu32( ABCD, E1, 0 );
				MSG0 = _mm_sha1msg1_epu32( MSG0, MSG1 );

				// Rounds 8-11
				MSG2 = _mm_loadu_si128( reinterpret_cast<const __m128i *>( data + 32 ) );
				MSG2 = _mm_shuffle_epi8( MSG2, MASK );
				E0 = _mm_sha1nexte_epu32( E0, MSG2 );
				E1 = ABCD;
				ABCD = _mm_sha1rnds4_epu32( ABCD, E0, 0 );
				MSG1 = _mm_sha1msg1_epu32( MSG1, MSG2 );
				MSG0 = _mm_xor_si128( MSG0, MSG2 );

				// Rounds 12-15
				MSG3 = _mm_loadu_si128( reinterpret_cast<const __m128i *>( data + 48 ) );
				MSG3 = _mm_shuffle_epi8( MSG3, MASK );
				E1 = _mm_sha1nexte_epu32( E1, MSG3 );
				E0 = ABCD;
				MSG0 = _mm_sha1msg2_epu32( MSG0, MSG3 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E1, 0 );
				MSG2 = _mm_sha1msg1_epu32( MSG2, MSG3 );
				MSG1 = _mm_xor_si128( MSG1, MSG3 );

				// Rounds 16-19
				E0 = _mm_sha1nexte_epu32( E0, MSG0 );
				E1 = ABCD;
				MSG1 = _mm_sha1msg2_epu32( MSG1, MSG0 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E0, 0 );
				MSG3 = _mm_sha1msg1_epu32( MSG3, MSG0 );
				MSG2 = _mm_xor_si128( MSG2, MSG0 );

				// Rounds 20-23
				E1 = _mm_sha1nexte_epu32( E1, MSG1 );
				E0 = ABCD;
				MSG2 = _mm_sha1msg2_epu32( MSG2, MSG1 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E1, 1 );
				MSG0 = _mm_sha1msg1_epu32( MSG0, MSG1 );
				MSG3 = _mm_xor_si128( MSG3, MSG1 );

				// Rounds 24-27
				E0 = _mm_sha1nexte_epu32( E0, MSG2 );
				E1 = ABCD;
				MSG3 = _mm_sha1msg2_epu32( MSG3, MSG2 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E0, 1 );
				MSG1 = _mm_sha1msg1_epu32( MSG1, MSG2 );
				MSG0 = _mm_xor_si128( MSG0, MSG2 );

				// Rounds 28-31
				E1 = _mm_sha1nexte_epu32( E1, MSG3 );
				E0 = ABCD;
				MSG0 = _mm_sha1msg2_epu32( MSG0, MSG3 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E1, 1 );
				MSG2 = _mm_sha1msg1_epu32( MSG2, MSG3 );
				MSG1 = _mm_xor_si128( MSG1, MSG3 );

				// Rounds 32-35
				E0 = _mm_sha1nexte_epu32( E0, MSG0 );
				E1 = ABCD;
				MSG1 = _mm_sha1msg2_epu32( MSG1, MSG0 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E0, 1 );
				MSG3 = _mm_sha1msg1_epu32( MSG3, MSG0 );
				MSG2 = _mm_xor_si128( MSG2, MSG0 );

				// Rounds 36-39
				E1 = _mm_sha1nexte_epu32( E1, MSG1 );
				E0 = ABCD;
				MSG2 = _mm_sha1msg2_epu32( MSG2, MSG1 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E1, 1 );
				MSG0 = _mm_sha1msg1_epu32( MSG0, MSG1 );
				MSG3 = _mm_xor_si128( MSG3, MSG1 );

				// Rounds 40-43
				E0 = _mm_sha1nexte_epu32( E0, MSG2 );
				E1 = ABCD;
				MSG3 = _mm_sha1msg2_epu32( MSG3, MSG2 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E0, 2 );
				MSG1 = _mm_sha1msg1_epu32( MSG1, MSG2 );
				MSG0 = _mm_xor_si128( MSG0, MSG2 );

				// Rounds 44-47
				E1 = _mm_sha1nexte_epu32( E1, MSG3 );
				E0 = ABCD;
				MSG0 = _mm_sha1msg2_epu32( MSG0, MSG3 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E1, 2 );
				MSG2 = _mm_sha1msg1_epu32( MSG2, MSG3 );
				MSG1 = _mm_xor_si128( MSG1, MSG3 );

				// Rounds 48-51
				E0 = _mm_sha1nexte_epu32( E0, MSG0 );
				E1 = ABCD;
				MSG1 = _mm_sha1msg2_epu32( MSG1, MSG0 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E0, 2 );
				MSG3 = _mm_sha1msg1_epu32( MSG3, MSG0 );
				MSG2 = _mm_xor_si128( MSG2, MSG0 );

				// Rounds 52-55
				E1 = _mm_sha1nexte_epu32( E1, MSG1 );
				E0 = ABCD;
				MSG2 = _mm_sha1msg2_epu32( MSG2, MSG1 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E1, 2 );
				MSG0 = _mm_sha1msg1_epu32( MSG0, MSG1 );
				MSG3 = _mm_xor_si128( MSG3, MSG1 );

				// Rounds 56-59
				E0 = _mm_sha1nexte_epu32( E0, MSG2 );
				E1 = ABCD;
				MSG3 = _mm_sha1msg2_epu32( MSG3, MSG2 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E0, 2 );
				MSG1 = _mm_sha1msg1_epu32( MSG1, MSG2 );
				MSG0 = _mm_xor_si128( MSG0, MSG2 );

				// Rounds 60-63
				E1 = _mm_sha1nexte_epu32( E1, MSG3 );
				E0 = ABCD;
				MSG0 = _mm_sha1msg2_epu32( MSG0, MSG3 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E1, 3 );
				MSG2 = _mm_sha1msg1_epu32( MSG2, MSG3 );
				MSG1 = _mm_xor_si128( MSG1, MSG3 );

				// Rounds 64-67
				E0 = _mm_sha1nexte_epu32( E0, MSG0 );
				E1 = ABCD;
				MSG1 = _mm_sha1msg2_epu32( MSG1, MSG0 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E0, 3 );
				MSG3 = _mm_sha1msg1_epu32( MSG3, MSG0 );
				MSG2 = _mm_xor_si128( MSG2, MSG0 );

				// Rounds 68-71
				E1 = _mm_sha1nexte_epu32( E1, MSG1 );
				E0 = ABCD;
				MSG2 = _mm_sha1msg2_epu32( MSG2, MSG1 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E1, 3 );
				MSG3 = _mm_xor_si128( MSG3, MSG1 );

				// Rounds 72-75
				E0 = _mm_sha1nexte_epu32( E0, MSG2 );
				E1 = ABCD;
				MSG3 = _mm_sha1msg2_epu32( MSG3, MSG2 );
				ABCD = _mm_sha1rnds4_epu32( ABCD, E0, 3 );

				// Rounds 76-79
				E1 = _mm_sha1nexte_epu32( E1, MSG3 );
				E0 = ABCD;
				ABCD = _mm_sha1rnds4_epu32( ABCD, E1, 3 );

				E0 = _mm_sha1nexte_epu32( E0, E0_SAVE );
				ABCD = _mm_add_epi32( ABCD, ABCD_SAVE );

				data += 64;
				--blockCount;
			}

			ABCD = _mm_shuffle_epi32( ABCD, 0x1B );
			_mm_storeu_si128( reinterpret_cast<__m128i *>( state ), ABCD );
			state[ 4 ] = static_cast<u32>( _mm_extract_epi32( E0, 3 ) );
		}
#endif

		// -- SHA-224 / SHA-256 --

		constexpr u32 SHA256_CONSTANTS[ 64 ] =
		{
			0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
			0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
			0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
			0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
			0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
			0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
			0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
			0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
		};

		void sha256_compress_block_sw( u32 state[ 8 ], const u8 *data )
		{
			u32 words[ 64 ];

			for ( i32 i = 0; i < 16; ++i )
				words[ i ] = load_be32( data + i * 4 );

			for ( i32 i = 16; i < 64; ++i )
			{
				u32 w15 = words[ i - 15 ];
				u32 w2 = words[ i - 2 ];
				u32 sigma0 = rotr32( w15, 7 ) ^ rotr32( w15, 18 ) ^ ( w15 >> 3 );
				u32 sigma1 = rotr32( w2, 17 ) ^ rotr32( w2, 19 ) ^ ( w2 >> 10 );
				words[ i ] = sigma1 + words[ i - 7 ] + sigma0 + words[ i - 16 ];
			}

			u32 a = state[ 0 ];
			u32 b = state[ 1 ];
			u32 c = state[ 2 ];
			u32 d = state[ 3 ];
			u32 e = state[ 4 ];
			u32 f = state[ 5 ];
			u32 g = state[ 6 ];
			u32 h = state[ 7 ];

			for ( i32 i = 0; i < 64; ++i )
			{
				u32 usigma1 = rotr32( e, 6 ) ^ rotr32( e, 11 ) ^ rotr32( e, 25 );
				u32 choice = ( e & f ) ^ ( ~e & g );
				u32 t0 = words[ i ] + SHA256_CONSTANTS[ i ] + usigma1 + choice + h;
				u32 usigma0 = rotr32( a, 2 ) ^ rotr32( a, 13 ) ^ rotr32( a, 22 );
				u32 majority = ( a & b ) ^ ( a & c ) ^ ( b & c );
				u32 t1 = usigma0 + majority;

				h = g;
				g = f;
				f = e;
				e = d + t0;
				d = c;
				c = b;
				b = a;
				a = t0 + t1;
			}

			state[ 0 ] += a;
			state[ 1 ] += b;
			state[ 2 ] += c;
			state[ 3 ] += d;
			state[ 4 ] += e;
			state[ 5 ] += f;
			state[ 6 ] += g;
			state[ 7 ] += h;
		}

#if HASH_DIGEST_X86
		HASH_DIGEST_TARGET_SHA
		void sha256_compress_blocks_hw( u32 state[ 8 ], const u8 *data, u64 blockCount )
		{
			__m128i STATE0, STATE1;
			__m128i MSG, TMP;
			__m128i MSG0, MSG1, MSG2, MSG3;
			__m128i ABEF_SAVE, CDGH_SAVE;
			const __m128i MASK = _mm_set_epi64x( 0x0c0d0e0f08090a0bLL, 0x0405060700010203LL );

			TMP = _mm_loadu_si128( reinterpret_cast<const __m128i *>( &state[ 0 ] ) );
			STATE1 = _mm_loadu_si128( reinterpret_cast<const __m128i *>( &state[ 4 ] ) );

			TMP = _mm_shuffle_epi32( TMP, 0xB1 );
			STATE1 = _mm_shuffle_epi32( STATE1, 0x1B );
			STATE0 = _mm_alignr_epi8( TMP, STATE1, 8 );
			STATE1 = _mm_blend_epi16( STATE1, TMP, 0xF0 );

			while ( blockCount > 0 )
			{
				ABEF_SAVE = STATE0;
				CDGH_SAVE = STATE1;

				// Rounds 0-3
				MSG = _mm_loadu_si128( reinterpret_cast<const __m128i *>( data + 0 ) );
				MSG0 = _mm_shuffle_epi8( MSG, MASK );
				MSG = _mm_add_epi32( MSG0, _mm_set_epi64x( static_cast<i64>( 0xE9B5DBA5B5C0FBCFULL ), static_cast<i64>( 0x71374491428A2F98ULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );

				// Rounds 4-7
				MSG1 = _mm_loadu_si128( reinterpret_cast<const __m128i *>( data + 16 ) );
				MSG1 = _mm_shuffle_epi8( MSG1, MASK );
				MSG = _mm_add_epi32( MSG1, _mm_set_epi64x( static_cast<i64>( 0xAB1C5ED5923F82A4ULL ), static_cast<i64>( 0x59F111F13956C25BULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );
				MSG0 = _mm_sha256msg1_epu32( MSG0, MSG1 );

				// Rounds 8-11
				MSG2 = _mm_loadu_si128( reinterpret_cast<const __m128i *>( data + 32 ) );
				MSG2 = _mm_shuffle_epi8( MSG2, MASK );
				MSG = _mm_add_epi32( MSG2, _mm_set_epi64x( static_cast<i64>( 0x550C7DC3243185BEULL ), static_cast<i64>( 0x12835B01D807AA98ULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );
				MSG1 = _mm_sha256msg1_epu32( MSG1, MSG2 );

				// Rounds 12-15
				MSG3 = _mm_loadu_si128( reinterpret_cast<const __m128i *>( data + 48 ) );
				MSG3 = _mm_shuffle_epi8( MSG3, MASK );
				MSG = _mm_add_epi32( MSG3, _mm_set_epi64x( static_cast<i64>( 0xC19BF1749BDC06A7ULL ), static_cast<i64>( 0x80DEB1FE72BE5D74ULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				TMP = _mm_alignr_epi8( MSG3, MSG2, 4 );
				MSG0 = _mm_add_epi32( MSG0, TMP );
				MSG0 = _mm_sha256msg2_epu32( MSG0, MSG3 );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );
				MSG2 = _mm_sha256msg1_epu32( MSG2, MSG3 );

				// Rounds 16-19
				MSG = _mm_add_epi32( MSG0, _mm_set_epi64x( static_cast<i64>( 0x240CA1CC0FC19DC6ULL ), static_cast<i64>( 0xEFBE4786E49B69C1ULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				TMP = _mm_alignr_epi8( MSG0, MSG3, 4 );
				MSG1 = _mm_add_epi32( MSG1, TMP );
				MSG1 = _mm_sha256msg2_epu32( MSG1, MSG0 );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );
				MSG3 = _mm_sha256msg1_epu32( MSG3, MSG0 );

				// Rounds 20-23
				MSG = _mm_add_epi32( MSG1, _mm_set_epi64x( static_cast<i64>( 0x76F988DA5CB0A9DCULL ), static_cast<i64>( 0x4A7484AA2DE92C6FULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				TMP = _mm_alignr_epi8( MSG1, MSG0, 4 );
				MSG2 = _mm_add_epi32( MSG2, TMP );
				MSG2 = _mm_sha256msg2_epu32( MSG2, MSG1 );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );
				MSG0 = _mm_sha256msg1_epu32( MSG0, MSG1 );

				// Rounds 24-27
				MSG = _mm_add_epi32( MSG2, _mm_set_epi64x( static_cast<i64>( 0xBF597FC7B00327C8ULL ), static_cast<i64>( 0xA831C66D983E5152ULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				TMP = _mm_alignr_epi8( MSG2, MSG1, 4 );
				MSG3 = _mm_add_epi32( MSG3, TMP );
				MSG3 = _mm_sha256msg2_epu32( MSG3, MSG2 );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );
				MSG1 = _mm_sha256msg1_epu32( MSG1, MSG2 );

				// Rounds 28-31
				MSG = _mm_add_epi32( MSG3, _mm_set_epi64x( static_cast<i64>( 0x1429296706CA6351ULL ), static_cast<i64>( 0xD5A79147C6E00BF3ULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				TMP = _mm_alignr_epi8( MSG3, MSG2, 4 );
				MSG0 = _mm_add_epi32( MSG0, TMP );
				MSG0 = _mm_sha256msg2_epu32( MSG0, MSG3 );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );
				MSG2 = _mm_sha256msg1_epu32( MSG2, MSG3 );

				// Rounds 32-35
				MSG = _mm_add_epi32( MSG0, _mm_set_epi64x( static_cast<i64>( 0x53380D134D2C6DFCULL ), static_cast<i64>( 0x2E1B213827B70A85ULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				TMP = _mm_alignr_epi8( MSG0, MSG3, 4 );
				MSG1 = _mm_add_epi32( MSG1, TMP );
				MSG1 = _mm_sha256msg2_epu32( MSG1, MSG0 );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );
				MSG3 = _mm_sha256msg1_epu32( MSG3, MSG0 );

				// Rounds 36-39
				MSG = _mm_add_epi32( MSG1, _mm_set_epi64x( static_cast<i64>( 0x92722C8581C2C92EULL ), static_cast<i64>( 0x766A0ABB650A7354ULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				TMP = _mm_alignr_epi8( MSG1, MSG0, 4 );
				MSG2 = _mm_add_epi32( MSG2, TMP );
				MSG2 = _mm_sha256msg2_epu32( MSG2, MSG1 );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );
				MSG0 = _mm_sha256msg1_epu32( MSG0, MSG1 );

				// Rounds 40-43
				MSG = _mm_add_epi32( MSG2, _mm_set_epi64x( static_cast<i64>( 0xC76C51A3C24B8B70ULL ), static_cast<i64>( 0xA81A664BA2BFE8A1ULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				TMP = _mm_alignr_epi8( MSG2, MSG1, 4 );
				MSG3 = _mm_add_epi32( MSG3, TMP );
				MSG3 = _mm_sha256msg2_epu32( MSG3, MSG2 );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );
				MSG1 = _mm_sha256msg1_epu32( MSG1, MSG2 );

				// Rounds 44-47
				MSG = _mm_add_epi32( MSG3, _mm_set_epi64x( static_cast<i64>( 0x106AA070F40E3585ULL ), static_cast<i64>( 0xD6990624D192E819ULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				TMP = _mm_alignr_epi8( MSG3, MSG2, 4 );
				MSG0 = _mm_add_epi32( MSG0, TMP );
				MSG0 = _mm_sha256msg2_epu32( MSG0, MSG3 );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );
				MSG2 = _mm_sha256msg1_epu32( MSG2, MSG3 );

				// Rounds 48-51
				MSG = _mm_add_epi32( MSG0, _mm_set_epi64x( static_cast<i64>( 0x34B0BCB52748774CULL ), static_cast<i64>( 0x1E376C0819A4C116ULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				TMP = _mm_alignr_epi8( MSG0, MSG3, 4 );
				MSG1 = _mm_add_epi32( MSG1, TMP );
				MSG1 = _mm_sha256msg2_epu32( MSG1, MSG0 );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );
				MSG3 = _mm_sha256msg1_epu32( MSG3, MSG0 );

				// Rounds 52-55
				MSG = _mm_add_epi32( MSG1, _mm_set_epi64x( static_cast<i64>( 0x682E6FF35B9CCA4FULL ), static_cast<i64>( 0x4ED8AA4A391C0CB3ULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				TMP = _mm_alignr_epi8( MSG1, MSG0, 4 );
				MSG2 = _mm_add_epi32( MSG2, TMP );
				MSG2 = _mm_sha256msg2_epu32( MSG2, MSG1 );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );

				// Rounds 56-59
				MSG = _mm_add_epi32( MSG2, _mm_set_epi64x( static_cast<i64>( 0x8CC7020884C87814ULL ), static_cast<i64>( 0x78A5636F748F82EEULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				TMP = _mm_alignr_epi8( MSG2, MSG1, 4 );
				MSG3 = _mm_add_epi32( MSG3, TMP );
				MSG3 = _mm_sha256msg2_epu32( MSG3, MSG2 );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );

				// Rounds 60-63
				MSG = _mm_add_epi32( MSG3, _mm_set_epi64x( static_cast<i64>( 0xC67178F2BEF9A3F7ULL ), static_cast<i64>( 0xA4506CEB90BEFFFAULL ) ) );
				STATE1 = _mm_sha256rnds2_epu32( STATE1, STATE0, MSG );
				MSG = _mm_shuffle_epi32( MSG, 0x0E );
				STATE0 = _mm_sha256rnds2_epu32( STATE0, STATE1, MSG );

				STATE0 = _mm_add_epi32( STATE0, ABEF_SAVE );
				STATE1 = _mm_add_epi32( STATE1, CDGH_SAVE );

				data += 64;
				--blockCount;
			}

			TMP = _mm_shuffle_epi32( STATE0, 0x1B );
			STATE1 = _mm_shuffle_epi32( STATE1, 0xB1 );
			STATE0 = _mm_blend_epi16( TMP, STATE1, 0xF0 );
			STATE1 = _mm_alignr_epi8( STATE1, TMP, 8 );

			_mm_storeu_si128( reinterpret_cast<__m128i *>( &state[ 0 ] ), STATE0 );
			_mm_storeu_si128( reinterpret_cast<__m128i *>( &state[ 4 ] ), STATE1 );
		}
#endif

		void sha256_compute( const u8 *data, u64 size, u32 state[ 8 ] )
		{
			const bool useHw = sha_extensions_available();
			const u64 blockCount = size / 64;

			if ( blockCount > 0 )
			{
#if HASH_DIGEST_X86
				if ( useHw )
				{
					sha256_compress_blocks_hw( state, data, blockCount );
				}
				else
#endif
				{
					for ( u64 block = 0; block < blockCount; ++block )
						sha256_compress_block_sw( state, data + block * 64 );
				}
			}

			u8 finalBlocks[ 128 ];
			const u64 remainder = size & 63;

			if ( remainder > 0 )
				std::memcpy( finalBlocks, data + ( size - remainder ), static_cast<std::size_t>( remainder ) );

			u64 finalSize = remainder + 1;
			finalBlocks[ remainder ] = 0x80;

			const u64 paddedSize = ( finalSize + 8 + 63 ) & ~static_cast<u64>( 63 );
			std::memset( finalBlocks + finalSize, 0, static_cast<std::size_t>( paddedSize - finalSize ) );
			store_be64( finalBlocks + paddedSize - 8, size << 3 );

#if HASH_DIGEST_X86
			if ( useHw )
			{
				sha256_compress_blocks_hw( state, finalBlocks, paddedSize / 64 );
			}
			else
#endif
			{
				for ( u64 block = 0; block < paddedSize / 64; ++block )
					sha256_compress_block_sw( state, finalBlocks + block * 64 );
			}
		}

		// -- SHA-384 / SHA-512 --

		constexpr u64 SHA512_CONSTANTS[ 80 ] =
		{
			0x428a2f98d728ae22, 0x7137449123ef65cd, 0xb5c0fbcfec4d3b2f, 0xe9b5dba58189dbbc,
			0x3956c25bf348b538, 0x59f111f1b605d019, 0x923f82a4af194f9b, 0xab1c5ed5da6d8118,
			0xd807aa98a3030242, 0x12835b0145706fbe, 0x243185be4ee4b28c, 0x550c7dc3d5ffb4e2,
			0x72be5d74f27b896f, 0x80deb1fe3b1696b1, 0x9bdc06a725c71235, 0xc19bf174cf692694,
			0xe49b69c19ef14ad2, 0xefbe4786384f25e3, 0x0fc19dc68b8cd5b5, 0x240ca1cc77ac9c65,
			0x2de92c6f592b0275, 0x4a7484aa6ea6e483, 0x5cb0a9dcbd41fbd4, 0x76f988da831153b5,
			0x983e5152ee66dfab, 0xa831c66d2db43210, 0xb00327c898fb213f, 0xbf597fc7beef0ee4,
			0xc6e00bf33da88fc2, 0xd5a79147930aa725, 0x06ca6351e003826f, 0x142929670a0e6e70,
			0x27b70a8546d22ffc, 0x2e1b21385c26c926, 0x4d2c6dfc5ac42aed, 0x53380d139d95b3df,
			0x650a73548baf63de, 0x766a0abb3c77b2a8, 0x81c2c92e47edaee6, 0x92722c851482353b,
			0xa2bfe8a14cf10364, 0xa81a664bbc423001, 0xc24b8b70d0f89791, 0xc76c51a30654be30,
			0xd192e819d6ef5218, 0xd69906245565a910, 0xf40e35855771202a, 0x106aa07032bbd1b8,
			0x19a4c116b8d2d0c8, 0x1e376c085141ab53, 0x2748774cdf8eeb99, 0x34b0bcb5e19b48a8,
			0x391c0cb3c5c95a63, 0x4ed8aa4ae3418acb, 0x5b9cca4f7763e373, 0x682e6ff3d6b2b8a3,
			0x748f82ee5defb2fc, 0x78a5636f43172f60, 0x84c87814a1f0ab72, 0x8cc702081a6439ec,
			0x90befffa23631e28, 0xa4506cebde82bde9, 0xbef9a3f7b2c67915, 0xc67178f2e372532b,
			0xca273eceea26619c, 0xd186b8c721c0c207, 0xeada7dd6cde0eb1e, 0xf57d4f7fee6ed178,
			0x06f067aa72176fba, 0x0a637dc5a2c898a6, 0x113f9804bef90dae, 0x1b710b35131c471b,
			0x28db77f523047d84, 0x32caab7b40c72493, 0x3c9ebe0a15c9bebc, 0x431d67c49c100d4c,
			0x4cc5d4becb3e42b6, 0x597f299cfc657e2a, 0x5fcb6fab3ad6faec, 0x6c44198c4a475817,
		};

		void sha512_compress_block_sw( u64 state[ 8 ], const u8 *data )
		{
			u64 words[ 80 ];

			for ( i32 i = 0; i < 16; ++i )
				words[ i ] = load_be64( data + i * 8 );

			for ( i32 i = 16; i < 80; ++i )
			{
				u64 w15 = words[ i - 15 ];
				u64 w2 = words[ i - 2 ];
				u64 sigma0 = rotr64( w15, 1 ) ^ rotr64( w15, 8 ) ^ ( w15 >> 7 );
				u64 sigma1 = rotr64( w2, 19 ) ^ rotr64( w2, 61 ) ^ ( w2 >> 6 );
				words[ i ] = sigma1 + words[ i - 7 ] + sigma0 + words[ i - 16 ];
			}

			u64 a = state[ 0 ];
			u64 b = state[ 1 ];
			u64 c = state[ 2 ];
			u64 d = state[ 3 ];
			u64 e = state[ 4 ];
			u64 f = state[ 5 ];
			u64 g = state[ 6 ];
			u64 h = state[ 7 ];

			for ( i32 i = 0; i < 80; ++i )
			{
				u64 usigma1 = rotr64( e, 14 ) ^ rotr64( e, 18 ) ^ rotr64( e, 41 );
				u64 choice = ( e & f ) ^ ( ~e & g );
				u64 t0 = words[ i ] + SHA512_CONSTANTS[ i ] + usigma1 + choice + h;
				u64 usigma0 = rotr64( a, 28 ) ^ rotr64( a, 34 ) ^ rotr64( a, 39 );
				u64 majority = ( a & b ) ^ ( a & c ) ^ ( b & c );
				u64 t1 = usigma0 + majority;

				h = g;
				g = f;
				f = e;
				e = d + t0;
				d = c;
				c = b;
				b = a;
				a = t0 + t1;
			}

			state[ 0 ] += a;
			state[ 1 ] += b;
			state[ 2 ] += c;
			state[ 3 ] += d;
			state[ 4 ] += e;
			state[ 5 ] += f;
			state[ 6 ] += g;
			state[ 7 ] += h;
		}

		void sha512_compute( const u8 *data, u64 size, u64 state[ 8 ] )
		{
			const u64 blockCount = size / 128;

			for ( u64 block = 0; block < blockCount; ++block )
				sha512_compress_block_sw( state, data + block * 128 );

			u8 finalBlocks[ 256 ];
			const u64 remainder = size & 127;

			if ( remainder > 0 )
				std::memcpy( finalBlocks, data + ( size - remainder ), static_cast<std::size_t>( remainder ) );

			const u64 finalSize = remainder + 1;
			finalBlocks[ remainder ] = 0x80;

			const u64 paddedSize = ( finalSize + 16 + 127 ) & ~static_cast<u64>( 127 );
			std::memset( finalBlocks + finalSize, 0, static_cast<std::size_t>( paddedSize - finalSize ) );
			store_be64( finalBlocks + paddedSize - 16, size >> 61 );
			store_be64( finalBlocks + paddedSize - 8, size << 3 );

			for ( u64 block = 0; block < paddedSize / 128; ++block )
				sha512_compress_block_sw( state, finalBlocks + block * 128 );
		}

		// -- RIPEMD-160 --

		[[nodiscard]] inline u32 ripemd160_f0( u32 x, u32 y, u32 z )
		{
			return x ^ y ^ z;
		}

		[[nodiscard]] inline u32 ripemd160_f1( u32 x, u32 y, u32 z )
		{
			return ( x & y ) | ( ~x & z );
		}

		[[nodiscard]] inline u32 ripemd160_f2( u32 x, u32 y, u32 z )
		{
			return ( x | ~y ) ^ z;
		}

		[[nodiscard]] inline u32 ripemd160_f3( u32 x, u32 y, u32 z )
		{
			return ( x & z ) | ( y & ~z );
		}

		[[nodiscard]] inline u32 ripemd160_f4( u32 x, u32 y, u32 z )
		{
			return x ^ ( y | ~z );
		}

		constexpr u32 RIPEMD160_WORD_INDEX[ 80 ] =
		{
			 0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15,
			 7,  4, 13,  1, 10,  6, 15,  3, 12,  0,  9,  5,  2, 14, 11,  8,
			 3, 10, 14,  4,  9, 15,  8,  1,  2,  7,  0,  6, 13, 11,  5, 12,
			 1,  9, 11, 10,  0,  8, 12,  4, 13,  3,  7, 15, 14,  5,  6,  2,
			 4,  0,  5,  9,  7, 12,  2, 10, 14,  1,  3,  8, 11,  6, 15, 13,
		};

		constexpr u32 RIPEMD160_WORD_INDEX_PRIME[ 80 ] =
		{
			 5, 14,  7,  0,  9,  2, 11,  4, 13,  6, 15,  8,  1, 10,  3, 12,
			 6, 11,  3,  7,  0, 13,  5, 10, 14, 15,  8, 12,  4,  9,  1,  2,
			15,  5,  1,  3,  7, 14,  6,  9, 11,  8, 12,  2, 10,  0,  4, 13,
			 8,  6,  4,  1,  3, 11, 15,  0,  5, 12,  2, 13,  9,  7, 10, 14,
			12, 15, 10,  4,  1,  5,  8,  7,  6,  2, 13, 14,  0,  3,  9, 11,
		};

		constexpr u32 RIPEMD160_ROTATE_LEFT[ 80 ] =
		{
			11, 14, 15, 12,  5,  8,  7,  9, 11, 13, 14, 15,  6,  7,  9,  8,
			 7,  6,  8, 13, 11,  9,  7, 15,  7, 12, 15,  9, 11,  7, 13, 12,
			11, 13,  6,  7, 14,  9, 13, 15, 14,  8, 13,  6,  5, 12,  7,  5,
			11, 12, 14, 15, 14, 15,  9,  8,  9, 14,  5,  6,  8,  6,  5, 12,
			 9, 15,  5, 11,  6,  8, 13, 12,  5, 12, 13, 14, 11,  8,  5,  6,
		};

		constexpr u32 RIPEMD160_ROTATE_LEFT_PRIME[ 80 ] =
		{
			 8,  9,  9, 11, 13, 15, 15,  5,  7,  7,  8, 11, 14, 14, 12,  6,
			 9, 13, 15,  7, 12,  8,  9, 11,  7,  7, 12,  7,  6, 15, 13, 11,
			 9,  7, 15, 11,  8,  6,  6, 14, 12, 13,  5, 14, 13, 13,  7,  5,
			15,  5,  8, 11, 14, 14,  6, 14,  6,  9, 12,  9, 12,  5, 15,  8,
			 8,  5, 12,  9, 12,  5, 14,  6,  8, 13,  6,  5, 15, 13, 11, 11,
		};

		void ripemd160_compress_block_sw( u32 state[ 5 ], const u8 *data )
		{
			u32 words[ 16 ];

			for ( i32 i = 0; i < 16; ++i )
				words[ i ] = load_le32( data + i * 4 );

			u32 al = state[ 0 ];
			u32 bl = state[ 1 ];
			u32 cl = state[ 2 ];
			u32 dl = state[ 3 ];
			u32 el = state[ 4 ];
			u32 ar = state[ 0 ];
			u32 br = state[ 1 ];
			u32 cr = state[ 2 ];
			u32 dr = state[ 3 ];
			u32 er = state[ 4 ];

			for ( i32 i = 0; i < 80; ++i )
			{
				u32 leftFunction;
				u32 rightFunction;
				u32 leftConstant;
				u32 rightConstant;

				if ( i < 16 )
				{
					leftFunction = ripemd160_f0( bl, cl, dl );
					rightFunction = ripemd160_f4( br, cr, dr );
					leftConstant = 0x00000000;
					rightConstant = 0x50a28be6;
				}
				else if ( i < 32 )
				{
					leftFunction = ripemd160_f1( bl, cl, dl );
					rightFunction = ripemd160_f3( br, cr, dr );
					leftConstant = 0x5a827999;
					rightConstant = 0x5c4dd124;
				}
				else if ( i < 48 )
				{
					leftFunction = ripemd160_f2( bl, cl, dl );
					rightFunction = ripemd160_f2( br, cr, dr );
					leftConstant = 0x6ed9eba1;
					rightConstant = 0x6d703ef3;
				}
				else if ( i < 64 )
				{
					leftFunction = ripemd160_f3( bl, cl, dl );
					rightFunction = ripemd160_f1( br, cr, dr );
					leftConstant = 0x8f1bbcdc;
					rightConstant = 0x7a6d76e9;
				}
				else
				{
					leftFunction = ripemd160_f4( bl, cl, dl );
					rightFunction = ripemd160_f0( br, cr, dr );
					leftConstant = 0xa953fd4e;
					rightConstant = 0x00000000;
				}

				u32 leftTemp = rotl32( al + leftFunction + words[ RIPEMD160_WORD_INDEX[ i ] ] + leftConstant, static_cast<i32>( RIPEMD160_ROTATE_LEFT[ i ] ) ) + el;
				al = el;
				el = dl;
				dl = rotl32( cl, 10 );
				cl = bl;
				bl = leftTemp;

				u32 rightTemp = rotl32( ar + rightFunction + words[ RIPEMD160_WORD_INDEX_PRIME[ i ] ] + rightConstant, static_cast<i32>( RIPEMD160_ROTATE_LEFT_PRIME[ i ] ) ) + er;
				ar = er;
				er = dr;
				dr = rotl32( cr, 10 );
				cr = br;
				br = rightTemp;
			}

			u32 temp = state[ 1 ] + cl + dr;
			state[ 1 ] = state[ 2 ] + dl + er;
			state[ 2 ] = state[ 3 ] + el + ar;
			state[ 3 ] = state[ 4 ] + al + br;
			state[ 4 ] = state[ 0 ] + bl + cr;
			state[ 0 ] = temp;
		}
	}

	bool sha_extensions_available()
	{
		static const bool available = []() -> bool
		{
#if HASH_DIGEST_X86
#if defined( __clang__ ) || defined( __GNUC__ )
			unsigned int eax = 0;
			unsigned int ebx = 0;
			unsigned int ecx = 0;
			unsigned int edx = 0;

			if ( __get_cpuid_max( 0, nullptr ) < 7 )
				return false;

			if ( !__get_cpuid( 1, &eax, &ebx, &ecx, &edx ) )
				return false;

			constexpr unsigned int required = ( 1u << 9 ) | ( 1u << 19 );
			if ( ( ecx & required ) != required )
				return false;

			__cpuid_count( 7, 0, eax, ebx, ecx, edx );
			return ( ebx & ( 1u << 29 ) ) != 0;
#elif defined( _MSC_VER )
			int info[ 4 ];

			__cpuid( info, 0 );
			if ( info[ 0 ] < 7 )
				return false;

			__cpuid( info, 1 );
			constexpr int required = ( 1 << 9 ) | ( 1 << 19 );
			if ( ( info[ 2 ] & required ) != required )
				return false;

			__cpuidex( info, 7, 0 );
			return ( info[ 1 ] & ( 1 << 29 ) ) != 0;
#else
			return false;
#endif
#else
			return false;
#endif
		}();

		return available;
	}

	Sha256Stream::Sha256Stream()
	{
		state[ 0 ] = 0x6a09e667;
		state[ 1 ] = 0xbb67ae85;
		state[ 2 ] = 0x3c6ef372;
		state[ 3 ] = 0xa54ff53a;
		state[ 4 ] = 0x510e527f;
		state[ 5 ] = 0x9b05688c;
		state[ 6 ] = 0x1f83d9ab;
		state[ 7 ] = 0x5be0cd19;
		useHardware = sha_extensions_available();
	}

	void Sha256Stream::update( const u8 *data, u64 size )
	{
		totalSize += size;

		if ( buffered > 0 )
		{
			u64 take = 64 - buffered;
			if ( take > size )
				take = size;
			if ( take > 0 )
			{
				std::memcpy( buffer + buffered, data, static_cast<std::size_t>( take ) );
				buffered += take;
				data += take;
				size -= take;
			}
			if ( buffered == 64 )
			{
#if HASH_DIGEST_X86
				if ( useHardware )
					sha256_compress_blocks_hw( state, buffer, 1 );
				else
#endif
					sha256_compress_block_sw( state, buffer );
				buffered = 0;
			}
		}

		if ( size >= 64 )
		{
			const u64 blockCount = size / 64;
#if HASH_DIGEST_X86
			if ( useHardware )
			{
				sha256_compress_blocks_hw( state, data, blockCount );
			}
			else
#endif
			{
				for ( u64 block = 0; block < blockCount; ++block )
					sha256_compress_block_sw( state, data + block * 64 );
			}
			data += blockCount * 64;
			size -= blockCount * 64;
		}

		if ( size > 0 )
		{
			std::memcpy( buffer, data, static_cast<std::size_t>( size ) );
			buffered = size;
		}
	}

	Digest32 Sha256Stream::finish()
	{
		u32 finalState[ 8 ];
		std::memcpy( finalState, state, sizeof( finalState ) );

		u8 finalBlocks[ 128 ];
		std::memset( finalBlocks, 0, sizeof( finalBlocks ) );
		if ( buffered > 0 )
			std::memcpy( finalBlocks, buffer, static_cast<std::size_t>( buffered ) );

		finalBlocks[ buffered ] = 0x80;
		const u64 finalSize = buffered + 1;
		const u64 paddedSize = ( finalSize + 8 + 63 ) & ~static_cast<u64>( 63 );
		std::memset( finalBlocks + finalSize, 0, static_cast<std::size_t>( paddedSize - finalSize ) );
		store_be64( finalBlocks + paddedSize - 8, totalSize << 3 );

#if HASH_DIGEST_X86
		if ( useHardware )
		{
			sha256_compress_blocks_hw( finalState, finalBlocks, paddedSize / 64 );
		}
		else
#endif
		{
			for ( u64 block = 0; block < paddedSize / 64; ++block )
				sha256_compress_block_sw( finalState, finalBlocks + block * 64 );
		}

		Digest32 digest;
		for ( i32 i = 0; i < 8; ++i )
			store_be32( digest.data() + i * 4, finalState[ i ] );
		return digest;
	}

	Digest20 sha1( const u8 *data, u64 size )
	{
		u32 state[ 5 ] =
		{
			0x67452301,
			0xefcdab89,
			0x98badcfe,
			0x10325476,
			0xc3d2e1f0,
		};

		const bool useHw = sha_extensions_available();
		const u64 blockCount = size / 64;

		if ( blockCount > 0 )
		{
#if HASH_DIGEST_X86
			if ( useHw )
			{
				sha1_compress_blocks_hw( state, data, blockCount );
			}
			else
#endif
			{
				for ( u64 block = 0; block < blockCount; ++block )
					sha1_compress_block_sw( state, data + block * 64 );
			}
		}

		u8 finalBlocks[ 128 ];
		const u64 remainder = size & 63;

		if ( remainder > 0 )
			std::memcpy( finalBlocks, data + ( size - remainder ), static_cast<std::size_t>( remainder ) );

		const u64 finalSize = remainder + 1;
		finalBlocks[ remainder ] = 0x80;

		const u64 paddedSize = ( finalSize + 8 + 63 ) & ~static_cast<u64>( 63 );
		std::memset( finalBlocks + finalSize, 0, static_cast<std::size_t>( paddedSize - finalSize ) );
		store_be64( finalBlocks + paddedSize - 8, size << 3 );

#if HASH_DIGEST_X86
		if ( useHw )
		{
			sha1_compress_blocks_hw( state, finalBlocks, paddedSize / 64 );
		}
		else
#endif
		{
			for ( u64 block = 0; block < paddedSize / 64; ++block )
				sha1_compress_block_sw( state, finalBlocks + block * 64 );
		}

		Digest20 digest;
		for ( i32 i = 0; i < 5; ++i )
			store_be32( digest.data() + i * 4, state[ i ] );
		return digest;
	}

	Digest28 sha224( const u8 *data, u64 size )
	{
		u32 state[ 8 ] =
		{
			0xc1059ed8,
			0x367cd507,
			0x3070dd17,
			0xf70e5939,
			0xffc00b31,
			0x68581511,
			0x64f98fa7,
			0xbefa4fa4,
		};

		sha256_compute( data, size, state );

		Digest28 digest;
		for ( i32 i = 0; i < 7; ++i )
			store_be32( digest.data() + i * 4, state[ i ] );
		return digest;
	}

	Digest32 sha256( const u8 *data, u64 size )
	{
		u32 state[ 8 ] =
		{
			0x6a09e667,
			0xbb67ae85,
			0x3c6ef372,
			0xa54ff53a,
			0x510e527f,
			0x9b05688c,
			0x1f83d9ab,
			0x5be0cd19,
		};

		sha256_compute( data, size, state );

		Digest32 digest;
		for ( i32 i = 0; i < 8; ++i )
			store_be32( digest.data() + i * 4, state[ i ] );
		return digest;
	}

	Digest48 sha384( const u8 *data, u64 size )
	{
		u64 state[ 8 ] =
		{
			0xcbbb9d5dc1059ed8,
			0x629a292a367cd507,
			0x9159015a3070dd17,
			0x152fecd8f70e5939,
			0x67332667ffc00b31,
			0x8eb44a8768581511,
			0xdb0c2e0d64f98fa7,
			0x47b5481dbefa4fa4,
		};

		sha512_compute( data, size, state );

		Digest48 digest;
		for ( i32 i = 0; i < 6; ++i )
			store_be64( digest.data() + i * 8, state[ i ] );
		return digest;
	}

	Digest64 sha512( const u8 *data, u64 size )
	{
		u64 state[ 8 ] =
		{
			0x6a09e667f3bcc908,
			0xbb67ae8584caa73b,
			0x3c6ef372fe94f82b,
			0xa54ff53a5f1d36f1,
			0x510e527fade682d1,
			0x9b05688c2b3e6c1f,
			0x1f83d9abfb41bd6b,
			0x5be0cd19137e2179,
		};

		sha512_compute( data, size, state );

		Digest64 digest;
		for ( i32 i = 0; i < 8; ++i )
			store_be64( digest.data() + i * 8, state[ i ] );
		return digest;
	}

	Digest20 ripemd160( const u8 *data, u64 size )
	{
		u32 state[ 5 ] =
		{
			0x67452301,
			0xefcdab89,
			0x98badcfe,
			0x10325476,
			0xc3d2e1f0,
		};

		const u64 blockCount = size / 64;

		for ( u64 block = 0; block < blockCount; ++block )
			ripemd160_compress_block_sw( state, data + block * 64 );

		u8 finalBlocks[ 128 ];
		const u64 remainder = size & 63;

		if ( remainder > 0 )
			std::memcpy( finalBlocks, data + ( size - remainder ), static_cast<std::size_t>( remainder ) );

		const u64 finalSize = remainder + 1;
		finalBlocks[ remainder ] = 0x80;

		const u64 paddedSize = ( finalSize + 8 + 63 ) & ~static_cast<u64>( 63 );
		std::memset( finalBlocks + finalSize, 0, static_cast<std::size_t>( paddedSize - finalSize ) );
		store_le64( finalBlocks + paddedSize - 8, size << 3 );

		for ( u64 block = 0; block < paddedSize / 64; ++block )
			ripemd160_compress_block_sw( state, finalBlocks + block * 64 );

		Digest20 digest;
		for ( i32 i = 0; i < 5; ++i )
			store_le32( digest.data() + i * 4, state[ i ] );
		return digest;
	}
}

#undef HASH_DIGEST_X86
#undef HASH_DIGEST_TARGET_SHA
