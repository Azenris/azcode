
#pragma once

#include "value.h"

struct Interpreter;
struct Node;

Value BuiltInNode_Struct_BASE64_Encode( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_BASE64_Decode( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_BASE64_EncodeBound( Interpreter *interpreter, Value &self, Node *args );
