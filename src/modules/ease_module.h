
#pragma once

#include "value.h"

struct Interpreter;
struct Node;

enum EASE
{
	EASE_LINEAR,
	EASE_IN_QUAD,
	EASE_OUT_QUAD,
	EASE_IN_OUT_QUAD,
	EASE_IN_CUBIC,
	EASE_OUT_CUBIC,
	EASE_IN_OUT_CUBIC,
	EASE_IN_QUART,
	EASE_OUT_QUART,
	EASE_IN_OUT_QUART,
	EASE_IN_QUINT,
	EASE_OUT_QUINT,
	EASE_IN_OUT_QUINT,
	EASE_IN_SINE,
	EASE_OUT_SINE,
	EASE_IN_OUT_SINE,
	EASE_IN_CIRC,
	EASE_OUT_CIRC,
	EASE_IN_OUT_CIRC,
	EASE_IN_EXPO,
	EASE_OUT_EXPO,
	EASE_IN_OUT_EXPO,
	EASE_IN_ELASTIC,
	EASE_OUT_ELASTIC,
	EASE_IN_OUT_ELASTIC,
	EASE_IN_BACK,
	EASE_OUT_BACK,
	EASE_IN_OUT_BACK,
	EASE_IN_BOUNCE,
	EASE_OUT_BOUNCE,
	EASE_IN_OUT_BOUNCE,
};

Value BuiltInNode_Ease_Linear( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InQuad( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_OutQuad( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InOutQuad( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InCubic( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_OutCubic( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InOutCubic( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InQuart( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_OutQuart( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InOutQuart( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InQuint( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_OutQuint( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InOutQuint( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InSine( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_OutSine( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InOutSine( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InCirc( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_OutCirc( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InOutCirc( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InExpo( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_OutExpo( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InOutExpo( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InElastic( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_OutElastic( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InOutElastic( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InBack( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_OutBack( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InOutBack( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InBounce( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_OutBounce( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_InOutBounce( Interpreter *interpreter, Value &self, Node *args );
Value BuiltInNode_Ease_Ease( Interpreter *interpreter, Value &self, Node *args );
