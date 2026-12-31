
#include <chrono>
#include <cstdint>
#include <limits>
#include <utility>

#include "random_module.h"
#include "interpreter.h"

// This code is splitmix64 & xoshiro256starstar & xoshiro256plus.
// It has been adapted to keep the random state local to the interpreter.
// For the original code see the links:
// https://prng.di.unimi.it/splitmix64.c
// https://xoshiro.di.unimi.it/xoshiro256starstar.c
// https://xoshiro.di.unimi.it/xoshiro256plus.c

namespace
{
	struct RandomState
	{
		u64 state[ 9 ] = {};
	};

	[[nodiscard]] u64 random_rotl( u64 value, i32 shift )
	{
		return ( value << shift ) | ( value >> ( 64 - shift ) );
	}

	[[nodiscard]] u64 random_splitmix_next( RandomState &random )
	{
		u64 z = ( random.state[ 0 ] += 0x9e3779b97f4a7c15 );
		z = ( z ^ ( z >> 30 ) ) * 0xbf58476d1ce4e5b9;
		z = ( z ^ ( z >> 27 ) ) * 0x94d049bb133111eb;
		return z ^ ( z >> 31 );
	}

	[[nodiscard]] u64 random_plus_next( RandomState &random )
	{
		u64 *state = &random.state[ 5 ];
		const u64 result = state[ 0 ] + state[ 3 ];
		const u64 t = state[ 1 ] << 17;

		state[ 2 ] ^= state[ 0 ];
		state[ 3 ] ^= state[ 1 ];
		state[ 1 ] ^= state[ 2 ];
		state[ 0 ] ^= state[ 3 ];
		state[ 2 ] ^= t;
		state[ 3 ] = random_rotl( state[ 3 ], 45 );

		return result;
	}

	void random_seed_state( RandomState &random, u64 seed )
	{
		random.state[ 0 ] = seed;
		for ( i32 i = 1; i < 9; ++i )
			random.state[ i ] = random_splitmix_next( random );
	}

	[[nodiscard]] RandomState &random_state()
	{
		static RandomState random = []
		{
			RandomState state;
			u64 seed = static_cast<u64>( std::chrono::steady_clock::now().time_since_epoch().count() );
			seed ^= static_cast<u64>( reinterpret_cast<std::uintptr_t>( &state ) );
			random_seed_state( state, seed );
			return state;
		}();

		return random;
	}

	[[nodiscard]] f32 random_nextf( RandomState &random )
	{
		return static_cast<f32>( random_plus_next( random ) >> 11 ) * ( 1.f / static_cast<f32>( static_cast<u64>( 1 ) << 53 ) );
	}

	[[nodiscard]] f64 random_nextd( RandomState &random )
	{
		return static_cast<f64>( random_plus_next( random ) >> 11 ) * ( 1.0 / static_cast<f64>( static_cast<u64>( 1 ) << 53 ) );
	}

	[[nodiscard]] f32 random_scale( RandomState &random )
	{
		f32 value = random_nextf( random );
		if ( value >= 1.0f )
			value = 0.99999994f;
		return value;
	}

	[[nodiscard]] i32 random_irandom_i32( RandomState &random, i32 maximum )
	{
		constexpr i32 Min = ( std::numeric_limits<i32>::lowest )();
		constexpr i32 Max = ( std::numeric_limits<i32>::max )();

		if ( maximum == Min )
			return static_cast<i32>( random_plus_next( random ) );
		if ( maximum == Max )
			return static_cast<i32>( random_plus_next( random ) & static_cast<u64>( static_cast<u32>( Max ) ) );

		const i32 adjustment = maximum > 0 ? 1 : ( maximum < 0 ? -1 : 0 );
		return static_cast<i32>( random_scale( random ) * static_cast<f32>( maximum + adjustment ) );
	}

	[[nodiscard]] i64 random_irandom_i64( RandomState &random, i64 maximum )
	{
		constexpr i64 Min = ( std::numeric_limits<i64>::lowest )();
		constexpr i64 Max = ( std::numeric_limits<i64>::max )();

		if ( maximum == Min )
			return static_cast<i64>( random_plus_next( random ) );
		if ( maximum == Max )
			return static_cast<i64>( random_plus_next( random ) >> 1 );

		const i64 adjustment = maximum > 0 ? 1 : ( maximum < 0 ? -1 : 0 );
		return static_cast<i64>( random_scale( random ) * static_cast<f32>( maximum + adjustment ) );
	}

	[[nodiscard]] i32 random_irandom_range_i32( RandomState &random, i32 minimum, i32 maximum )
	{
		if ( minimum > maximum )
			std::swap( minimum, maximum );

		constexpr i32 Min = ( std::numeric_limits<i32>::lowest )();
		constexpr i32 Max = ( std::numeric_limits<i32>::max )();

		if ( minimum == 0 && maximum == Max )
			return static_cast<i32>( random_plus_next( random ) & static_cast<u64>( static_cast<u32>( Max ) ) );
		if ( minimum == Min && maximum == Max )
			return static_cast<i32>( random_plus_next( random ) );

		const u32 span = static_cast<u32>( maximum ) - static_cast<u32>( minimum ) + 1;
		const f32 scaled = random_scale( random ) * static_cast<f32>( span );
		return static_cast<i32>( static_cast<u32>( minimum ) + static_cast<u32>( scaled ) );
	}

	[[nodiscard]] i64 random_irandom_range_i64( RandomState &random, i64 minimum, i64 maximum )
	{
		if ( minimum > maximum )
			std::swap( minimum, maximum );

		constexpr i64 Min = ( std::numeric_limits<i64>::lowest )();
		constexpr i64 Max = ( std::numeric_limits<i64>::max )();

		if ( minimum == 0 && maximum == Max )
			return static_cast<i64>( random_plus_next( random ) >> 1 );
		if ( minimum == Min && maximum == Max )
			return static_cast<i64>( random_plus_next( random ) );

		const u64 span = static_cast<u64>( maximum ) - static_cast<u64>( minimum ) + 1;
		const f32 scaled = random_scale( random ) * static_cast<f32>( span );
		return static_cast<i64>( static_cast<u64>( minimum ) + static_cast<u64>( static_cast<i64>( scaled ) ) );
	}

	[[nodiscard]] Value random_arg_value( Interpreter *interpreter, Node *arg )
	{
		Value value = interpreter->run( arg );
		return value.deref();
	}
}

Value BuiltInNode_Struct_RANDOM_SetSeed( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "set_seed", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value seedValue = random_arg_value( interpreter, arg );
	RandomState &random = random_state();

	if ( seedValue.type == ValueType::Arr )
	{
		if ( seedValue.arr.size() != 9 )
			interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, arg, "set_seed expects an array of 9 values." );

		for ( u64 i = 0; i < 9; ++i )
		{
			Value &entry = seedValue.arr[ i ].deref();
			random.state[ i ] = static_cast<u64>( entry.get_as_i64( interpreter, arg ) );
		}
	}
	else
	{
		random_seed_state( random, static_cast<u64>( seedValue.get_as_i64( interpreter, arg ) ) );
	}

	return 0;
}

Value BuiltInNode_Struct_RANDOM_GetState( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "get_state", args, 0 );
	RandomState &random = random_state();
	Value state( ValueType::Arr );
	state.arr.reserve( 9 );

	for ( u64 value : random.state )
		state.arr.push_back( static_cast<i64>( value ) );

	return state;
}

Value BuiltInNode_Struct_RANDOM_I32( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "i32", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value maximumValue = random_arg_value( interpreter, arg );
	Value &maximum = maximumValue.deref();
	RandomState &random = random_state();
	return random_irandom_i32( random, maximum.get_as_i32( interpreter, arg ) );
}

Value BuiltInNode_Struct_RANDOM_I32Range( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "i32_range", args, 2 );
	Arg arg = &args->children[ 0 ];
	Node *minimumNode = arg.next();
	Node *maximumNode = arg;
	Value minimumValue = random_arg_value( interpreter, minimumNode );
	Value maximumValue = random_arg_value( interpreter, maximumNode );
	Value &minimum = minimumValue.deref();
	Value &maximum = maximumValue.deref();
	RandomState &random = random_state();

	return random_irandom_range_i32(
		random,
		minimum.get_as_i32( interpreter, minimumNode ),
		maximum.get_as_i32( interpreter, maximumNode ) );
}

Value BuiltInNode_Struct_RANDOM_I64( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "i64", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value maximumValue = random_arg_value( interpreter, arg );
	Value &maximum = maximumValue.deref();
	RandomState &random = random_state();
	return random_irandom_i64( random, maximum.get_as_i64( interpreter, arg ) );
}

Value BuiltInNode_Struct_RANDOM_I64Range( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "i64_range", args, 2 );
	Arg arg = &args->children[ 0 ];
	Node *minimumNode = arg.next();
	Node *maximumNode = arg;
	Value minimumValue = random_arg_value( interpreter, minimumNode );
	Value maximumValue = random_arg_value( interpreter, maximumNode );
	Value &minimum = minimumValue.deref();
	Value &maximum = maximumValue.deref();
	RandomState &random = random_state();

	return random_irandom_range_i64(
		random,
		minimum.get_as_i64( interpreter, minimumNode ),
		maximum.get_as_i64( interpreter, maximumNode ) );
}

Value BuiltInNode_Struct_RANDOM_F32( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	RandomState &random = random_state();

	if ( args->children.empty() )
		return static_cast<f64>( random_nextf( random ) );

	if ( args->children.size() == 1 )
	{
		Arg arg = &args->children[ 0 ];
		Value maximumValue = random_arg_value( interpreter, arg );
		Value &maximum = maximumValue.deref();
		const f32 result = random_scale( random ) * static_cast<f32>( maximum.get_as_f64( interpreter, arg ) );
		return static_cast<f64>( result );
	}

	interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "f32 received incorrect arguments. Got {} expected 0 or 1.", args->children.size() );
}

Value BuiltInNode_Struct_RANDOM_F32Range( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "f32_range", args, 2 );
	Arg arg = &args->children[ 0 ];
	Node *minimumNode = arg.next();
	Node *maximumNode = arg;
	Value minimumValue = random_arg_value( interpreter, minimumNode );
	Value maximumValue = random_arg_value( interpreter, maximumNode );
	Value &minimum = minimumValue.deref();
	Value &maximum = maximumValue.deref();
	f32 minFloat = static_cast<f32>( minimum.get_as_f64( interpreter, minimumNode ) );
	f32 maxFloat = static_cast<f32>( maximum.get_as_f64( interpreter, maximumNode ) );

	if ( minFloat > maxFloat )
		std::swap( minFloat, maxFloat );

	RandomState &random = random_state();
	const f32 result = minFloat + random_scale( random ) * ( maxFloat - minFloat );
	return static_cast<f64>( result );
}

Value BuiltInNode_Struct_RANDOM_F64( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	RandomState &random = random_state();

	if ( args->children.empty() )
		return random_nextd( random );

	if ( args->children.size() == 1 )
	{
		Arg arg = &args->children[ 0 ];
		Value maximumValue = random_arg_value( interpreter, arg );
		Value &maximum = maximumValue.deref();
		return random_nextd( random ) * maximum.get_as_f64( interpreter, arg );
	}

	interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "f64 received incorrect arguments. Got {} expected 0 or 1.", args->children.size() );
}

Value BuiltInNode_Struct_RANDOM_F64Range( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "f64_range", args, 2 );
	Arg arg = &args->children[ 0 ];
	Node *minimumNode = arg.next();
	Node *maximumNode = arg;
	Value minimumValue = random_arg_value( interpreter, minimumNode );
	Value maximumValue = random_arg_value( interpreter, maximumNode );
	Value &minimum = minimumValue.deref();
	Value &maximum = maximumValue.deref();
	f64 minFloat = minimum.get_as_f64( interpreter, minimumNode );
	f64 maxFloat = maximum.get_as_f64( interpreter, maximumNode );

	if ( minFloat > maxFloat )
		std::swap( minFloat, maxFloat );

	RandomState &random = random_state();
	return minFloat + random_nextd( random ) * ( maxFloat - minFloat );
}

Value BuiltInNode_Struct_RANDOM_IProc( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "iproc", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value chanceValue = random_arg_value( interpreter, arg );
	Value &chance = chanceValue.deref();
	RandomState &random = random_state();
	return static_cast<i32>( chance.get_as_i64( interpreter, arg ) > random_irandom_i32( random, 99 ) );
}

Value BuiltInNode_Struct_RANDOM_Proc( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "proc", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value chanceValue = random_arg_value( interpreter, arg );
	Value &chance = chanceValue.deref();
	const f32 chanceFloat = static_cast<f32>( chance.get_as_f64( interpreter, arg ) );
	RandomState &random = random_state();
	return static_cast<i32>( static_cast<i32>( chanceFloat * 100000.0f ) > random_irandom_i32( random, 99 * 100000 ) );
}
