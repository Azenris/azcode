#pragma once

#include "value.h"

struct Interpreter;
struct Node;

Value BuiltInNode_Struct_AZCODE_Version( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_AZCODE_PrintVersion( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_AZCODE_License( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_AZCODE_PrintLicense( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_AZCODE_Started( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_AZCODE_PrintStarted( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_AZCODE_Runtime( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_AZCODE_PrintRuntime( Interpreter *interpreter, Value &self, Node *args );
