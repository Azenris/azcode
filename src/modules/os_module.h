
#pragma once

#include "value.h"

struct Interpreter;
struct Node;

Value BuiltInNode_Struct_OS_MkDir( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_Rm( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_Open( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_Close( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_Exists( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_FileSize( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_Read( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_ReadLine( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_ReadFile( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_Write( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_WriteLine( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_GetTime( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_GetDate( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_GetTimer( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_List( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_EntryType( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_Structure( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_Copy( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_Move( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Struct_OS_Archive( Interpreter *interpreter, Value &self, Node *args );