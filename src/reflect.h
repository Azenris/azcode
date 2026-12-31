
#pragma once

#include "value.h"

struct Interpreter;
struct Node;

Value BuiltInNode_Reflect_GlobalCount( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Reflect_LocalCount( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Reflect_GlobalNames( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Reflect_LocalNames( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Reflect_GlobalVariables( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Reflect_LocalVariables( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Reflect_VariableType( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Reflect_DeleteGlobal( Interpreter *interpreter, Value &self, Node *args );
