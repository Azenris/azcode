
#pragma once

#include "value.h"

struct Interpreter;
struct Node;

Value BuiltInNode_Struct_RANDOM_SetSeed( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_RANDOM_GetState( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_RANDOM_I32( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_RANDOM_I32Range( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_RANDOM_I64( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_RANDOM_I64Range( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_RANDOM_F32( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_RANDOM_F32Range( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_RANDOM_F64( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_RANDOM_F64Range( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_RANDOM_IProc( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_RANDOM_Proc( Interpreter *interpreter, Value &self, Node *args );
