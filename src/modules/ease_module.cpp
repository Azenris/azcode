
#include <cmath>

#include "ease_module.h"
#include "interpreter.h"

using EaseCurve = f64 (*)( f64 );

namespace
{
	constexpr f64 Pi = 3.141592653589793238462643383279502884;

	f64 ease_linear( f64 x )
	{
		return x;
	}

	f64 ease_in_quad( f64 x )
	{
		return x * x;
	}

	f64 ease_out_quad( f64 x )
	{
		const f64 inv = 1.0 - x;
		return 1.0 - inv * inv;
	}

	f64 ease_in_out_quad( f64 x )
	{
		return x < 0.5
			? 2.0 * x * x
			: 1.0 - std::pow( -2.0 * x + 2.0, 2 ) / 2.0;
	}

	f64 ease_in_cubic( f64 x )
	{
		return x * x * x;
	}

	f64 ease_out_cubic( f64 x )
	{
		return 1.0 - std::pow( 1.0 - x, 3 );
	}

	f64 ease_in_out_cubic( f64 x )
	{
		return x < 0.5
			? 4.0 * x * x * x
			: 1.0 - std::pow( -2.0 * x + 2.0, 3 ) / 2.0;
	}

	f64 ease_in_quart( f64 x )
	{
		return x * x * x * x;
	}

	f64 ease_out_quart( f64 x )
	{
		return 1.0 - std::pow( 1.0 - x, 4 );
	}

	f64 ease_in_out_quart( f64 x )
	{
		return x < 0.5
			? 8.0 * x * x * x * x
			: 1.0 - std::pow( -2.0 * x + 2.0, 4 ) / 2.0;
	}

	f64 ease_in_quint( f64 x )
	{
		return x * x * x * x * x;
	}

	f64 ease_out_quint( f64 x )
	{
		return 1.0 - std::pow( 1.0 - x, 5 );
	}

	f64 ease_in_out_quint( f64 x )
	{
		return x < 0.5
			? 16.0 * x * x * x * x * x
			: 1.0 - std::pow( -2.0 * x + 2.0, 5 ) / 2.0;
	}

	f64 ease_in_sine( f64 x )
	{
		return 1.0 - std::cos( ( x * Pi ) / 2.0 );
	}

	f64 ease_out_sine( f64 x )
	{
		return std::sin( ( x * Pi ) / 2.0 );
	}

	f64 ease_in_out_sine( f64 x )
	{
		return -( std::cos( Pi * x ) - 1.0 ) / 2.0;
	}

	f64 ease_in_circ( f64 x )
	{
		return 1.0 - std::sqrt( 1.0 - x * x );
	}

	f64 ease_out_circ( f64 x )
	{
		const f64 inv = x - 1.0;
		return std::sqrt( 1.0 - inv * inv );
	}

	f64 ease_in_out_circ( f64 x )
	{
		if ( x < 0.5 )
		{
			const f64 v = 2.0 * x;
			return ( 1.0 - std::sqrt( 1.0 - v * v ) ) / 2.0;
		}

		const f64 v = -2.0 * x + 2.0;
		return ( std::sqrt( 1.0 - v * v ) + 1.0 ) / 2.0;
	}

	f64 ease_in_expo( f64 x )
	{
		if ( x == 0.0 )
			return 0.0;
		return std::pow( 2.0, 10.0 * x - 10.0 );
	}

	f64 ease_out_expo( f64 x )
	{
		if ( x == 1.0 )
			return 1.0;
		return 1.0 - std::pow( 2.0, -10.0 * x );
	}

	f64 ease_in_out_expo( f64 x )
	{
		if ( x == 0.0 )
			return 0.0;
		if ( x == 1.0 )
			return 1.0;
		return x < 0.5
			? std::pow( 2.0, 20.0 * x - 10.0 ) / 2.0
			: ( 2.0 - std::pow( 2.0, -20.0 * x + 10.0 ) ) / 2.0;
	}

	f64 ease_in_elastic( f64 x )
	{
		if ( x == 0.0 )
			return 0.0;
		if ( x == 1.0 )
			return 1.0;
		const f64 c1 = ( 2.0 * Pi ) / 3.0;
		return std::pow( 2.0, 10.0 * x - 10.0 ) * std::sin( ( x * 10.0 - 10.75 ) * c1 );
	}

	f64 ease_out_elastic( f64 x )
	{
		if ( x == 0.0 )
			return 0.0;
		if ( x == 1.0 )
			return 1.0;
		const f64 c1 = ( 2.0 * Pi ) / 3.0;
		return std::pow( 2.0, -10.0 * x ) * std::sin( ( x * 10.0 - 0.75 ) * c1 ) + 1.0;
	}

	f64 ease_in_out_elastic( f64 x )
	{
		if ( x == 0.0 )
			return 0.0;
		if ( x == 1.0 )
			return 1.0;
		const f64 c1 = ( 2.0 * Pi ) / 4.5;
		return x < 0.5
			? -( std::pow( 2.0, 20.0 * x - 10.0 ) * std::sin( ( 20.0 * x - 11.125 ) * c1 ) ) / 2.0
			: ( std::pow( 2.0, -20.0 * x + 10.0 ) * std::sin( ( 20.0 * x - 11.125 ) * c1 ) ) / 2.0 + 1.0;
	}

	f64 ease_in_back( f64 x )
	{
		constexpr f64 c1 = 1.70158;
		constexpr f64 c2 = c1 + 1.0;
		return c2 * x * x * x - c1 * x * x;
	}

	f64 ease_out_back( f64 x )
	{
		constexpr f64 c1 = 1.70158;
		constexpr f64 c2 = c1 + 1.0;
		const f64 inv = x - 1.0;
		return 1.0 + c2 * inv * inv * inv + c1 * inv * inv;
	}

	f64 ease_in_out_back( f64 x )
	{
		constexpr f64 c1 = 1.70158;
		constexpr f64 c2 = c1 * 1.525;
		return x < 0.5
			? ( std::pow( 2.0 * x, 2 ) * ( ( c2 + 1.0 ) * 2.0 * x - c2 ) ) / 2.0
			: ( std::pow( 2.0 * x - 2.0, 2 ) * ( ( c2 + 1.0 ) * ( x * 2.0 - 2.0 ) + c2 ) + 2.0 ) / 2.0;
	}

	f64 ease_out_bounce( f64 x )
	{
		constexpr f64 n1 = 7.5625;
		constexpr f64 d1 = 2.75;

		if ( x < 1.0 / d1 )
			return n1 * x * x;
		if ( x < 2.0 / d1 )
		{
			x -= 1.5 / d1;
			return n1 * x * x + 0.75;
		}
		if ( x < 2.5 / d1 )
		{
			x -= 2.25 / d1;
			return n1 * x * x + 0.9375;
		}

		x -= 2.625 / d1;
		return n1 * x * x + 0.984375;
	}

	f64 ease_in_bounce( f64 x )
	{
		return 1.0 - ease_out_bounce( 1.0 - x );
	}

	f64 ease_in_out_bounce( f64 x )
	{
		return x < 0.5
			? ( 1.0 - ease_out_bounce( 1.0 - 2.0 * x ) ) / 2.0
			: ( 1.0 + ease_out_bounce( 2.0 * x - 1.0 ) ) / 2.0;
	}

	constexpr EaseCurve EaseCurves[] =
	{
		ease_linear,
		ease_in_quad,
		ease_out_quad,
		ease_in_out_quad,
		ease_in_cubic,
		ease_out_cubic,
		ease_in_out_cubic,
		ease_in_quart,
		ease_out_quart,
		ease_in_out_quart,
		ease_in_quint,
		ease_out_quint,
		ease_in_out_quint,
		ease_in_sine,
		ease_out_sine,
		ease_in_out_sine,
		ease_in_circ,
		ease_out_circ,
		ease_in_out_circ,
		ease_in_expo,
		ease_out_expo,
		ease_in_out_expo,
		ease_in_elastic,
		ease_out_elastic,
		ease_in_out_elastic,
		ease_in_back,
		ease_out_back,
		ease_in_out_back,
		ease_in_bounce,
		ease_out_bounce,
		ease_in_out_bounce,
	};

	f64 ease_lerp( f64 t, f64 start, f64 end )
	{
		return start + ( end - start ) * t;
	}

	f64 ease_arg( Interpreter *interpreter, Node *arg )
	{
		return interpreter->run( arg ).get_as_f64( interpreter, arg );
	}

	Value ease_apply( Interpreter *interpreter, Node *args, u64 offset, EaseCurve curve )
	{
		if ( args->children.size() < offset )
			interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "ease function received incorrect arguments." );

		const u64 count = args->children.size() - offset;
		auto arg = [&]( u64 index ) -> Node *
		{
			return args->children[ offset + index ];
		};

		switch ( count )
		{
		case 1:
			return curve( ease_arg( interpreter, arg( 0 ) ) );

		case 3:
			{
				f64 perc = ease_arg( interpreter, arg( 0 ) );
				f64 start = ease_arg( interpreter, arg( 1 ) );
				f64 end = ease_arg( interpreter, arg( 2 ) );
				return ease_lerp( curve( perc ), start, end );
			}

		case 4:
			{
				f64 frameCurrent = ease_arg( interpreter, arg( 0 ) );
				f64 frameEnd = ease_arg( interpreter, arg( 1 ) );
				f64 start = ease_arg( interpreter, arg( 2 ) );
				f64 end = ease_arg( interpreter, arg( 3 ) );
				f64 perc = frameEnd == 0.0 ? 0.0 : frameCurrent / frameEnd;
				return ease_lerp( curve( perc ), start, end );
			}

		default:
			break;
		}

		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "ease function received incorrect arguments." );
	}
}

#define EASE_BUILTIN( Name, Curve ) \
Value BuiltInNode_Ease_##Name( Interpreter *interpreter, Value &self, Node *args ) \
{ \
	(void)self; \
	return ease_apply( interpreter, args, 0, Curve ); \
}

EASE_BUILTIN( Linear, ease_linear )
EASE_BUILTIN( InQuad, ease_in_quad )
EASE_BUILTIN( OutQuad, ease_out_quad )
EASE_BUILTIN( InOutQuad, ease_in_out_quad )
EASE_BUILTIN( InCubic, ease_in_cubic )
EASE_BUILTIN( OutCubic, ease_out_cubic )
EASE_BUILTIN( InOutCubic, ease_in_out_cubic )
EASE_BUILTIN( InQuart, ease_in_quart )
EASE_BUILTIN( OutQuart, ease_out_quart )
EASE_BUILTIN( InOutQuart, ease_in_out_quart )
EASE_BUILTIN( InQuint, ease_in_quint )
EASE_BUILTIN( OutQuint, ease_out_quint )
EASE_BUILTIN( InOutQuint, ease_in_out_quint )
EASE_BUILTIN( InSine, ease_in_sine )
EASE_BUILTIN( OutSine, ease_out_sine )
EASE_BUILTIN( InOutSine, ease_in_out_sine )
EASE_BUILTIN( InCirc, ease_in_circ )
EASE_BUILTIN( OutCirc, ease_out_circ )
EASE_BUILTIN( InOutCirc, ease_in_out_circ )
EASE_BUILTIN( InExpo, ease_in_expo )
EASE_BUILTIN( OutExpo, ease_out_expo )
EASE_BUILTIN( InOutExpo, ease_in_out_expo )
EASE_BUILTIN( InElastic, ease_in_elastic )
EASE_BUILTIN( OutElastic, ease_out_elastic )
EASE_BUILTIN( InOutElastic, ease_in_out_elastic )
EASE_BUILTIN( InBack, ease_in_back )
EASE_BUILTIN( OutBack, ease_out_back )
EASE_BUILTIN( InOutBack, ease_in_out_back )
EASE_BUILTIN( InBounce, ease_in_bounce )
EASE_BUILTIN( OutBounce, ease_out_bounce )
EASE_BUILTIN( InOutBounce, ease_in_out_bounce )

#undef EASE_BUILTIN

Value BuiltInNode_Ease_Ease( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;

	if ( args->children.empty() )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "ease received incorrect arguments." );

	Node *idNode = args->children[ 0 ];
	i32 id = interpreter->run( idNode ).get_as_i32( interpreter, idNode );
	if ( id < 0 || id >= static_cast<i32>( ARRAY_LENGTH( EaseCurves ) ) )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "ease received an unknown ease id." );

	return ease_apply( interpreter, args, 1, EaseCurves[ id ] );
}
