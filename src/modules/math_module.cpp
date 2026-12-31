
#include <cmath>
#include <limits>

#include "math_module.h"
#include "interpreter.h"

using BinaryMathFunction = f64 (*)( f64, f64 );
using UnaryValueMethod = Value ( Value::* )( Interpreter *, Node * );

static f64 math_arg_f64( Interpreter *interpreter, Node *arg )
{
	return interpreter->run( arg ).get_as_f64( interpreter, arg );
}

static Value math_arg_value( Interpreter *interpreter, Node *arg )
{
	Value value = interpreter->run( arg );
	return value.deref();
}

static Value math_unary( Interpreter *interpreter, Value &self, Node *args, UnaryValueMethod method, const char *name )
{
	(void)self;
	interpreter->expect_arg( name, args, 1 );
	Arg arg = &args->children[ 0 ];
	Node *argNode = arg;
	Value value = interpreter->run( argNode );
	return ( value.*method )( interpreter, argNode );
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

Value BuiltInNode_Struct_MATH_Abs( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::abs, "abs" );
}

Value BuiltInNode_Struct_MATH_Ceil( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::ceil, "ceil" );
}

Value BuiltInNode_Struct_MATH_Floor( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::floor, "floor" );
}

Value BuiltInNode_Struct_MATH_Round( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::round, "round" );
}

Value BuiltInNode_Struct_MATH_Trunc( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::trunc, "trunc" );
}

Value BuiltInNode_Struct_MATH_Frac( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::frac, "frac" );
}

Value BuiltInNode_Struct_MATH_Sign( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::sign, "sign" );
}

Value BuiltInNode_Struct_MATH_Sqrt( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::sqrt, "sqrt" );
}

Value BuiltInNode_Struct_MATH_Cbrt( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::cbrt, "cbrt" );
}

Value BuiltInNode_Struct_MATH_Exp( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::exp, "exp" );
}

Value BuiltInNode_Struct_MATH_Exp2( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::exp2, "exp2" );
}

Value BuiltInNode_Struct_MATH_Log( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::log, "log" );
}

Value BuiltInNode_Struct_MATH_Log10( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::log10, "log10" );
}

Value BuiltInNode_Struct_MATH_Log2( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::log2, "log2" );
}

Value BuiltInNode_Struct_MATH_Pow( Interpreter *interpreter, Value &self, Node *args )
{
	return math_binary( interpreter, self, args, static_cast<BinaryMathFunction>( std::pow ), "pow" );
}

Value BuiltInNode_Struct_MATH_Sin( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::sin, "sin" );
}

Value BuiltInNode_Struct_MATH_Cos( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::cos, "cos" );
}

Value BuiltInNode_Struct_MATH_Tan( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::tan, "tan" );
}

Value BuiltInNode_Struct_MATH_Asin( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::asin, "asin" );
}

Value BuiltInNode_Struct_MATH_Acos( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::acos, "acos" );
}

Value BuiltInNode_Struct_MATH_Atan( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::atan, "atan" );
}

Value BuiltInNode_Struct_MATH_Atan2( Interpreter *interpreter, Value &self, Node *args )
{
	return math_binary( interpreter, self, args, static_cast<BinaryMathFunction>( std::atan2 ), "atan2" );
}

Value BuiltInNode_Struct_MATH_Sinh( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::sinh, "sinh" );
}

Value BuiltInNode_Struct_MATH_Cosh( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::cosh, "cosh" );
}

Value BuiltInNode_Struct_MATH_Tanh( Interpreter *interpreter, Value &self, Node *args )
{
	return math_unary( interpreter, self, args, &Value::tanh, "tanh" );
}

Value BuiltInNode_Struct_MATH_Hypot( Interpreter *interpreter, Value &self, Node *args )
{
	return math_binary( interpreter, self, args, static_cast<BinaryMathFunction>( std::hypot ), "hypot" );
}

Value BuiltInNode_Struct_MATH_Min( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "min", args, 2 );
	Arg arg = &args->children[ 0 ];
	Node *leftNode = arg.next();
	Node *rightNode = arg;
	Value left = math_arg_value( interpreter, leftNode );
	Value right = math_arg_value( interpreter, rightNode );
	return right < left ? right : left;
}

Value BuiltInNode_Struct_MATH_Max( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "max", args, 2 );
	Arg arg = &args->children[ 0 ];
	Node *leftNode = arg.next();
	Node *rightNode = arg;
	Value left = math_arg_value( interpreter, leftNode );
	Value right = math_arg_value( interpreter, rightNode );
	return right > left ? right : left;
}

Value BuiltInNode_Struct_MATH_Clamp( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "clamp", args, 3 );
	Arg arg = &args->children[ 0 ];
	Node *valueNode = arg.next();
	Node *boundANode = arg.next();
	Node *boundBNode = arg;
	Value value = math_arg_value( interpreter, valueNode );
	Value boundA = math_arg_value( interpreter, boundANode );
	Value boundB = math_arg_value( interpreter, boundBNode );
	Value &low = boundA < boundB ? boundA : boundB;
	Value &high = boundA < boundB ? boundB : boundA;
	if ( value < low )
		return low;
	if ( value > high )
		return high;
	return value;
}

Value BuiltInNode_Struct_MATH_NextPowerOf2( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "next_power_of_2", args, 1 );
	Arg arg = &args->children[ 0 ];
	Node *argNode = arg;
	i64 value = interpreter->run( argNode ).get_as_i64( interpreter, argNode );
	if ( value <= 1 )
		return static_cast<i64>( 1 );

	u64 target = static_cast<u64>( value );
	u64 power = 1;
	while ( power < target )
		power <<= 1;

	if ( power > static_cast<u64>( ( std::numeric_limits<i64>::max )() ) )
		return static_cast<f64>( power );
	return static_cast<i64>( power );
}

Value BuiltInNode_Struct_MATH_IsPowerOf2( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "is_power_of_2", args, 1 );
	Arg arg = &args->children[ 0 ];
	Node *argNode = arg;
	i64 value = interpreter->run( argNode ).get_as_i64( interpreter, argNode );
	if ( value <= 0 )
		return static_cast<i32>( 0 );
	u64 unsignedValue = static_cast<u64>( value );
	return static_cast<i32>( ( unsignedValue & ( unsignedValue - 1 ) ) == 0 );
}
