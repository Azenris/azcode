
#pragma once

#include "value.h"

struct Interpreter;
struct Node;

Value BuiltInNode_Struct_MATH_Abs( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Ceil( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Floor( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Round( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Trunc( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Frac( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Sign( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Sqrt( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Cbrt( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Exp( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Exp2( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Log( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Log10( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Log2( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Pow( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Sin( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Cos( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Tan( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Asin( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Acos( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Atan( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Atan2( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Sinh( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Cosh( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Tanh( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Hypot( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Min( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Max( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_Clamp( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_NextPowerOf2( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_MATH_IsPowerOf2( Interpreter *interpreter, Value &self, Node *args );
