
#include <cmath>
#include <limits>

#include "math_module.h"
#include "interpreter.h"

using UnaryMathFunction = f64 (*)( f64 );
using BinaryMathFunction = f64 (*)( f64, f64 );

static f64 math_arg_f64( Interpreter *interpreter, Node *arg )
{
	return interpreter->run( arg ).get_as_f64( interpreter, arg );
}

static Value math_unary( Interpreter *interpreter, Value &self, Node *args, UnaryMathFunction func, const char *name )
{
	(void)self;
	interpreter->expect_arg( name, args, 1 );
	Arg arg = &args->children[ 0 ];
	return func( math_arg_f64( interpreter, arg ) );
}

static Value math_binary( Interpreter *interpreter, Value &self, Node *args, BinaryMathFunction func, const char *name )
{
	(void)self;
	interpreter->expect_arg( name, args, 2 );
	Arg arg = &args->children[ 0 ];
	Node *leftNode = arg.next();
	Node *rightNode = arg;
	f64 left = math_arg_f64( interpreter, leftNode );
	f64 right = math_arg_f64( interpreter, rightNode );
	return func( left, right );
}

static Value math_rounding( Interpreter *interpreter, Value &self, Node *args, UnaryMathFunction func, const char *name )
{
	(void)self;
	interpreter->expect_arg( name, args, 1 );
	Arg arg = &args->children[ 0 ];
	Value value = interpreter->run( arg );
	Value &deref = value.deref();

	if ( deref.type == ValueType::NumberI32 )
		return static_cast<i64>( deref.valueI32 );
	if ( deref.type == ValueType::NumberI64 )
		return deref.valueI64;

	f64 result = func( deref.get_as_f64( interpreter, arg ) );

	constexpr f64 I64LowerBound = static_cast<f64>( std::numeric_limits<i64>::lowest() );
	constexpr f64 I64UpperBoundExclusive = -I64LowerBound;
	if ( result >= I64LowerBound && result < I64UpperBoundExclusive )
		return static_cast<i64>( result );

	return result;
}

Value BuiltInNode_Struct_MATH_Abs( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "abs", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value value = interpreter->run( arg );
	Value &deref = value.deref();

	if ( deref.type == ValueType::NumberI32 )
	{
		i64 number = deref.valueI32;
		return number < 0 ? -number : number;
	}
	if ( deref.type == ValueType::NumberI64 )
	{
		i64 number = deref.valueI64;
		if ( number >= 0 )
			return number;
		if ( number == std::numeric_limits<i64>::lowest() )
			return std::fabs( static_cast<f64>( number ) );
		return -number;
	}

	return std::fabs( deref.get_as_f64( interpreter, arg ) );
}

Value BuiltInNode_Struct_MATH_Ceil( Interpreter *interpreter, Value &self, Node *args )
{
	return math_rounding( interpreter, self, args, static_cast<UnaryMathFunction>( std::ceil ), "ceil" );
}

Value BuiltInNode_Struct_MATH_Floor( Interpreter *interpreter, Value &self, Node *args )
{
	return math_rounding( interpreter, self, args, static_cast<UnaryMathFunction>( std::floor ), "floor" );
}

Value BuiltInNode_Struct_MATH_Round( Interpreter *interpreter, Value &self, Node *args )
{
	return math_rounding( interpreter, self, args, static_cast<UnaryMathFunction>( std::round ), "round" );
}

Value BuiltInNode_Struct_MATH_Trunc( Interpreter *interpreter, Value &self, Node *args )
{
	return math_rounding( interpreter, self, args, static_cast<UnaryMathFunction>( std::trunc ), "trunc" );
}

Value BuiltInNode_Struct_MATH_Frac( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "frac", args, 1 );
	Arg arg = &args->children[ 0 ];
	f64 number = math_arg_f64( interpreter, arg );
	return number - std::trunc( number );
}

Value BuiltInNode_Struct_MATH_Sign( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "sign", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value value = interpreter->run( arg );
	Value &deref = value.deref();

	if ( deref.type == ValueType::NumberI32 )
		return static_cast<i64>( deref.valueI32 > 0 ? 1 : deref.valueI32 < 0 ? -1 : 0 );
	if ( deref.type == ValueType::NumberI64 )
		return static_cast<i64>( deref.valueI64 > 0 ? 1 : deref.valueI64 < 0 ? -1 : 0 );

	f64 number = deref.get_as_f64( interpreter, arg );
	if ( std::isnan( number ) )
		return static_cast<i64>( 0 );
	return static_cast<i64>( number > 0 ? 1 : number < 0 ? -1 : 0 );
}

Value BuiltInNode_Struct_MATH_Sqrt( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::sqrt ), "sqrt" );
}

Value BuiltInNode_Struct_MATH_Cbrt( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::cbrt ), "cbrt" );
}

Value BuiltInNode_Struct_MATH_Exp( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::exp ), "exp" );
}

Value BuiltInNode_Struct_MATH_Exp2( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::exp2 ), "exp2" );
}

Value BuiltInNode_Struct_MATH_Log( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::log ), "log" );
}

Value BuiltInNode_Struct_MATH_Log10( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::log10 ), "log10" );
}

Value BuiltInNode_Struct_MATH_Log2( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::log2 ), "log2" );
}

Value BuiltInNode_Struct_MATH_Pow( Interpreter *interpreter, Value &self, Node *args )
{
	return math_binary( interpreter, self, args, static_cast<BinaryMathFunction>( std::pow ), "pow" );
}

Value BuiltInNode_Struct_MATH_Sin( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::sin ), "sin" );
}

Value BuiltInNode_Struct_MATH_Cos( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::cos ), "cos" );
}

Value BuiltInNode_Struct_MATH_Tan( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::tan ), "tan" );
}

Value BuiltInNode_Struct_MATH_Asin( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::asin ), "asin" );
}

Value BuiltInNode_Struct_MATH_Acos( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::acos ), "acos" );
}

Value BuiltInNode_Struct_MATH_Atan( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::atan ), "atan" );
}

Value BuiltInNode_Struct_MATH_Atan2( Interpreter *interpreter, Value &self, Node *args )
{
	return math_binary( interpreter, self, args, static_cast<BinaryMathFunction>( std::atan2 ), "atan2" );
}

Value BuiltInNode_Struct_MATH_Sinh( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::sinh ), "sinh" );
}

Value BuiltInNode_Struct_MATH_Cosh( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::cosh ), "cosh" );
}

Value BuiltInNode_Struct_MATH_Tanh( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, static_cast<UnaryMathFunction>( std::tanh ), "tanh" );
}

Value BuiltInNode_Struct_MATH_Hypot( Interpreter *interpreter, Value &self, Node *args )
{
	return math_binary( interpreter, self, args, static_cast<BinaryMathFunction>( std::hypot ), "hypot" );
}
