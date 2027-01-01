
#pragma once

#include "value.h"

struct Interpreter;
struct Node;

Value BuiltInNode_Struct_HASH_CRC32( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_HASH_FNV1a( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_HASH_Murmur( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_HASH_SHA1( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_HASH_SHA224( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_HASH_SHA256( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_HASH_SHA384( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_HASH_SHA512( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_HASH_RIPEMD160( Interpreter *interpreter, Value &self, Node *args );
