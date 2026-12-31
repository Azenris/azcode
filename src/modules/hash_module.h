
#pragma once

#include "value.h"

struct Interpreter;
struct Node;

Value BuiltInNode_Struct_HASH_CRC32( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_HASH_FNV1a( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_HASH_Murmur( Interpreter *interpreter, Value &self, Node *args );
