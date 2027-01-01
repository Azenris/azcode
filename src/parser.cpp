
#include <iostream>
#include <format>
#include <cassert>

#include "parser.h"
#include "builtin_functions.h"

[[noreturn]] static void parser_fatal( RESULT_CODE resultCode, const char *message )
{
	con::println( stderr, "[Parser] {}", message );
	exit( resultCode );
}

[[noreturn]] static void parser_fatal( RESULT_CODE resultCode, const std::string message )
{
	con::println( stderr, "[Parser] {}", message );
	exit( resultCode );
}

template <typename... T>
[[noreturn]] static void parser_fatal( RESULT_CODE resultCode, std::format_string<T...> fmt, T&&... args )
{
	con::println( stderr, "[Parser] {}", std::format( fmt, std::forward<T>( args )...) );
	exit( resultCode );
}

[[nodiscard]] static Value run_calculation( Node *node, bool *valid )
{
	switch ( node->type )
	{
	case NodeID::Number:
		return node->value;

	case NodeID::UnaryOperation:
		switch ( node->token->id )
		{
		case TokenID::Minus: return -run_calculation( node->left, valid );
		case TokenID::Plus: return run_calculation( node->left, valid );
		default: break;
		}
		break;

	case NodeID::Operation:
		switch ( node->token->id )
		{
		case TokenID::Minus:				return run_calculation( node->left, valid )  - run_calculation( node->right, valid );
		case TokenID::Plus:					return run_calculation( node->left, valid )  + run_calculation( node->right, valid );
		case TokenID::Divide:				return run_calculation( node->left, valid )  / run_calculation( node->right, valid );
		case TokenID::Asterisk:				return run_calculation( node->left, valid )  * run_calculation( node->right, valid );
		case TokenID::Amp:					return run_calculation( node->left, valid )  & run_calculation( node->right, valid );
		case TokenID::Pipe:					return run_calculation( node->left, valid )  | run_calculation( node->right, valid );
		case TokenID::Hat:					return run_calculation( node->left, valid )  ^ run_calculation( node->right, valid );
		case TokenID::Percent:				return run_calculation( node->left, valid )  % run_calculation( node->right, valid );
		case TokenID::DoubleAssign:			return run_calculation( node->left, valid ) == run_calculation( node->right, valid );
		case TokenID::ExclamationAssign:	return run_calculation( node->left, valid ) != run_calculation( node->right, valid );
		case TokenID::GreaterThan:			return run_calculation( node->left, valid )  > run_calculation( node->right, valid );
		case TokenID::GreaterOrEqual:		return run_calculation( node->left, valid ) >= run_calculation( node->right, valid );
		case TokenID::LesserThan:			return run_calculation( node->left, valid )  < run_calculation( node->right, valid );
		case TokenID::LesserOrEqual:		return run_calculation( node->left, valid ) <= run_calculation( node->right, valid );
		default: break;
		}
		break;

	default:
		break;
	}

	*valid = false;

	return 0;
}

static void delete_node_tree( Parser *parser, Node *node )
{
	if ( !node )
		return;

	std::vector<Node*> nodes;
	nodes.push_back( node );

	while ( !nodes.empty() )
	{
		Node *current = nodes.back();
		nodes.pop_back();

		if ( current->left )
			nodes.push_back( current->left );
		if ( current->right )
			nodes.push_back( current->right );
		for ( auto child : current->children )
			nodes.push_back( child );

		parser->nodeArena.destroy( current );
	}
}

static bool fold_constants( Parser *parser, Node *node )
{
	if ( !node )
		return false;

	bool leftConstant = fold_constants( parser, node->left );
	bool rightConstant = fold_constants( parser, node->right );

	for ( auto child : node->children )
		fold_constants( parser, child );

	if ( node->type == NodeID::Number )
		return true;

	if ( node->type == NodeID::UnaryOperation && leftConstant )
	{
		bool valid = true;

		Value value = run_calculation( node, &valid );

		if ( valid )
		{
			delete_node_tree( parser, node->left );
			node->type = NodeID::Number;
			node->value = value;
			node->left = nullptr;
			node->right = nullptr;
			return true;
		}
	}

	if ( node->type == NodeID::Operation && leftConstant && rightConstant )
	{
		bool valid = true;

		Value value = run_calculation( node, &valid );

		if ( valid )
		{
			delete_node_tree( parser, node->left );
			delete_node_tree( parser, node->right );
			node->type = NodeID::Number;
			node->value = value;
			node->left = nullptr;
			node->right = nullptr;
			return true;
		}
	}

	return false;
}

// Forward Decl
static Node *parser_parse( Parser *parser );
static Node *parser_parse_primary( Parser *parser );
static Node *parser_parse_identifier_assign( Parser *parser, IdentifierType identifierType, i32 depth );
static Node *parser_parse_identifier( Parser *parser, Node **identiferNode = nullptr, IdentifierType identifierType = IdentifierType::Unknown, i32 depth = -1 );
static Node *parser_index_identifier( Parser *parser, Node *node, IdentifierType identifierType, i32 depth, bool createIfMissing );

static i32 parser_scope_depth( Parser *parser )
{
	return parser->scope.empty() ? 0 : static_cast<i32>( parser->scope.size() ) - 1;
}

static const Value *parser_find_enum( Parser *parser, const std::string &name )
{
	i32 scopeIdx = static_cast<i32>( parser->scope.size() ) - 1;

	while ( scopeIdx >= 0 )
	{
		ParserScope &scope = parser->scope[ scopeIdx ];
		auto iter = scope.enums.find( name );
		if ( iter != scope.enums.end() )
			return &iter->second;

		if ( scope.functionBLock )
		{
			if ( scopeIdx == 0 )
				return nullptr;
			scopeIdx = 0;
			continue;
		}

		--scopeIdx;
	}

	return nullptr;
}

static Node *new_node( Parser *parser, NodeID type, Token *token )
{
	Node *node = parser->nodeArena.create();
	if ( !node )
		parser_fatal( RESULT_CODE_RAN_OUT_OF_MEMORY, "Ran out of memory for new nodes. ( {} )", *token );
	node->type = type;
	node->token = token;
	node->value = token ? token->value : nullptr;
	node->left = nullptr;
	node->right = nullptr;
	node->scope = parser_scope_depth( parser );
	return node;
}

static Token *parser_consume( Parser *parser, TokenID tokenID )
{
	if ( parser->token->id != tokenID )
		parser_fatal( RESULT_CODE_UNEXPECTED_TOKEN, "Unexpected token( {} ) wanted ( {} ).", *parser->token, tokenID );
	Token *token = &parser->tokens[ parser->tokenIndex++ ];
	parser->token = &parser->tokens[ parser->tokenIndex ];
	return token;
}

static Token *parser_ignore( Parser *parser, TokenID tokenID )
{
	while ( parser->token->id == tokenID )
		parser->token = &parser->tokens[ ++parser->tokenIndex ];
	return parser->token;
}

static void add_return_if_needed( Parser *parser, Node *node )
{
	if ( node->children.empty() || node->children.back()->token->id != TokenID::Keyword || node->children.back()->value.keywordID != KeywordID::Return )
	{
		// Implicit return will return the value 0
		Node *returnNode = new_node( parser, NodeID::Return, nullptr );
		returnNode->value = static_cast<i32>( 0 );
		node->children.push_back( returnNode );
	}
}

[[nodiscard]] static i32 get_operator_precedence( TokenID tokenID )
{
	switch ( tokenID )
	{
	case TokenID::Minus: return 1;
	case TokenID::Plus: return 1;
	case TokenID::Divide: return 0;
	case TokenID::Asterisk: return 0;
	case TokenID::Amp: return 2;
	case TokenID::Pipe: return 4;
	case TokenID::Hat: return 3;
	case TokenID::Percent: return 0;
	case TokenID::DoubleAssign: return 5;
	case TokenID::ExclamationAssign: return 5;
	case TokenID::GreaterThan: return 5;
	case TokenID::GreaterOrEqual: return 5;
	case TokenID::LesserThan: return 5;
	case TokenID::LesserOrEqual: return 5;
	default: break;
	}

	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected operator precendence token( {} ).", tokenID );
}

// precendence
// 5 * 1 + 1
//
// evals as 10
// 5 * ( 1 + 1 )
// -------------
//    |
//   op*
//  /   \
// 5     op+
//      /   \
//     1     1
// -------------
// but wanted:
// evals as 6
// (5 * 1 ) + 1
//
//       |
//      op+
//     /   \
//   op*    1
//  /   \
// 5     1

static Node *parser_parse_operator( Parser *parser, Node *node )
{
	switch ( parser->token->id )
	{
	case TokenID::Minus:
	case TokenID::Plus:
	case TokenID::Divide:
	case TokenID::Asterisk:
	case TokenID::Amp:
	case TokenID::Pipe:
	case TokenID::Hat:
	case TokenID::Percent:
	case TokenID::DoubleAssign:
	case TokenID::ExclamationAssign:
	case TokenID::GreaterThan:
	case TokenID::GreaterOrEqual:
	case TokenID::LesserThan:
	case TokenID::LesserOrEqual:
		{
			Token *token = parser_consume( parser, parser->token->id );
			Node *op = new_node( parser, NodeID::Operation, token );
			op->left = node;
			Node *right = parser_parse( parser );
			op->right = right;
			if ( op->right->type == NodeID::Operation && get_operator_precedence( right->token->id ) > get_operator_precedence( op->token->id ) )
			{
				op->right = right->left;
				right->left = op;
				node = right;
			}
			else
			{
				node = op;
			}
		}
		break;

	default:
		break;
	}

	return node;
}

static Node *parser_parse_func_decl_args( Parser *parser, Node *node )
{
	Node *args = new_node( parser, NodeID::FunctionArgs, nullptr );

	parser_ignore( parser, TokenID::NewLine );
	parser_consume( parser, TokenID::ParenOpen );
	parser_ignore( parser, TokenID::NewLine );

	if ( parser->token->id != TokenID::ParenClose )
	{
		args->children.push_back( parser_parse_identifier( parser, nullptr, IdentifierType::Local ) );
		parser_ignore( parser, TokenID::NewLine );

		while ( parser->token->id == TokenID::Comma )
		{
			parser_consume( parser, TokenID::Comma );
			parser_ignore( parser, TokenID::NewLine );
			if ( parser->token->id == TokenID::ParenClose )
				break;
			args->children.push_back( parser_parse_identifier( parser, nullptr, IdentifierType::Local ) );
			parser_ignore( parser, TokenID::NewLine );
		}
	}

	parser_consume( parser, TokenID::ParenClose );

	if ( args->children.empty() )
	{
		parser->nodeArena.destroy( args );
		args = nullptr;
	}

	return args;
}

static void parser_parse_func_args( Parser *parser, Node *node )
{
	parser_ignore( parser, TokenID::NewLine );
	parser_consume( parser, TokenID::ParenOpen );
	parser_ignore( parser, TokenID::NewLine );

	if ( parser->token->id != TokenID::ParenClose )
	{
		node->children.push_back( parser_parse( parser ) );
		parser_ignore( parser, TokenID::NewLine );

		while ( parser->token->id == TokenID::Comma )
		{
			parser_consume( parser, TokenID::Comma );
			parser_ignore( parser, TokenID::NewLine );
			node->children.push_back( parser_parse( parser ) );
			parser_ignore( parser, TokenID::NewLine );
		}
	}

	parser_consume( parser, TokenID::ParenClose );
}

static void parser_parse_codeblock_contents( Parser *parser, Node *node )
{
	parser_ignore( parser, TokenID::NewLine );
	parser_consume( parser, TokenID::BraceOpen );
	parser_ignore( parser, TokenID::NewLine );

	while ( parser->token->id != TokenID::BraceClose )
	{
		node->children.push_back( parser_parse( parser ) );
		parser_ignore( parser, TokenID::NewLine );
	}

	parser_consume( parser, TokenID::BraceClose );
}

static void parser_store_scope_variables( ParserScope &scope )
{
	scope.node->value = static_cast<i32>( scope.variables.size() );
	scope.node->variableNames.assign( scope.variables.size(), std::string() );

	for ( auto &entry : scope.variables )
	{
		if ( entry.second < 0 || entry.second >= static_cast<i32>( scope.variables.size() ) )
			continue;
		if ( !entry.first.empty() && entry.first[ 0 ] == '\x01' )
			continue;
		scope.node->variableNames[ entry.second ] = entry.first;
	}
}

static void parser_pop_scope( Parser *parser )
{
	parser_store_scope_variables( parser->scope.back() );
	parser->scope.pop_back();
}

// Placeholder reserves slot 0 without exposing the name "lidx", so a loop
// variable named "lidx" can still be declared as a separate local slot.
static constexpr const char *LIDX_PLACEHOLDER = "\x01placeholder-lidx";

static void parser_reserve_lidx( Parser *parser )
{
	std::unordered_map<std::string, i32> &variables = parser->scope.back().variables;
	assert( variables.empty() );
	[[maybe_unused]] auto result = variables.emplace( LIDX_PLACEHOLDER, 0 );
	assert( result.second );
}

static void parser_name_lidx( Parser *parser, const std::string &name )
{
	std::unordered_map<std::string, i32> &variables = parser->scope.back().variables;
	[[maybe_unused]] auto removed = variables.erase( LIDX_PLACEHOLDER );
	assert( removed == 1 );
	variables.emplace( name, 0 );
}

static void parser_bind_lidx( Parser *parser )
{
	std::unordered_map<std::string, i32> &variables = parser->scope.back().variables;
	if ( variables.find( "lidx" ) != variables.end() )
		return;

	parser_name_lidx( parser, "lidx" );
}

static bool parser_has_named_lidx( Parser *parser )
{
	if ( parser->token->id != TokenID::Identifier )
		return false;

	i32 index = parser->tokenIndex + 1;
	while ( index < static_cast<i32>( parser->tokens.size() ) && parser->tokens[ index ].id == TokenID::NewLine )
		++index;

	return index < static_cast<i32>( parser->tokens.size() ) && parser->tokens[ index ].id == TokenID::Comma;
}

static void parser_parse_named_lidx( Parser *parser )
{
	Token *token = parser_consume( parser, TokenID::Identifier );
	parser_name_lidx( parser, token->value.valueString );
	parser_ignore( parser, TokenID::NewLine );
	parser_consume( parser, TokenID::Comma );
}

static i32 parser_parse_print_stream( Parser *parser )
{
	if ( parser->token->id != TokenID::Period )
		return 0;

	parser_consume( parser, TokenID::Period );
	Token *token = parser_consume( parser, TokenID::Identifier );

	if ( token->value.valueString == "out" )
		return 0;
	if ( token->value.valueString == "err" )
		return 1;

	parser_fatal( RESULT_CODE_UNEXPECTED_TOKEN, "Unexpected print stream \"{}\". Expected \"out\" or \"err\".", token->value.valueString );
}

static Node *parser_parse_sleep( Parser *parser, Token *token )
{
	Node *node = new_node( parser, NodeID::Sleep, token );
	Value total = 0.0;
	bool hasDuration = false;

	while ( parser->token->id != TokenID::NewLine && parser->token->id != TokenID::EndOfFile && parser->token->id != TokenID::BraceClose )
	{
		Node *duration = parser_parse( parser );

		f64 multiplier = 1.0;

		if ( parser->token->id == TokenID::Identifier )
		{
			Token *unitToken = parser_consume( parser, TokenID::Identifier );
			const std::string &unit = unitToken->value.valueString;

			if ( unit == "ms" )
				multiplier = 0.001;
			else if ( unit == "s" )
				multiplier = 1.0;
			else if ( unit == "m" )
				multiplier = 60.0;
			else if ( unit == "h" )
				multiplier = 3600.0;
			else if ( unit == "d" )
				multiplier = 86400.0;
			else
				parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected sleep unit \"{}\". Expected ms, s, m, h, or d.", unit );
		}

		bool valid = true;
		Value amount = run_calculation( duration, &valid );
		if ( valid )
		{
			delete_node_tree( parser, duration );
			total = total + amount * Value( multiplier );
		}
		else
		{
			Node *component = new_node( parser, NodeID::Operation, duration->token );
			component->left = duration;
			component->value = Value( multiplier );
			node->children.push_back( component );
		}

		hasDuration = true;
	}

	if ( !hasDuration )
		parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Sleep expects a duration." );

	node->value = total;
	return node;
}

static Value parser_parse_enum_value( Parser *parser, Token *nameToken )
{
	Node *valueNode = parser_parse( parser );
	fold_constants( parser, valueNode );

	if ( !valueNode || valueNode->type != NodeID::Number )
		parser_fatal( RESULT_CODE_UNEXPECTED_VALUE, "Enum \"{}\" requires a constant number value.", nameToken->value.valueString );

	Value value = valueNode->value;
	delete_node_tree( parser, valueNode );
	return value;
}

static Node *parser_parse_enum( Parser *parser, Token *token )
{
	Token *nameToken = parser_consume( parser, TokenID::Identifier );
	parser_ignore( parser, TokenID::NewLine );

	bool hasAssign = false;
	if ( parser->token->id == TokenID::Assign )
	{
		parser_consume( parser, TokenID::Assign );
		parser_ignore( parser, TokenID::NewLine );
		hasAssign = true;
	}

	if ( parser->token->id == TokenID::BraceOpen )
	{
		parser_consume( parser, TokenID::BraceOpen );
		parser_ignore( parser, TokenID::NewLine );

		const std::string &enumName = nameToken->value.valueString;
		Value nextValue = static_cast<i32>( 0 );

		while ( parser->token->id != TokenID::BraceClose )
		{
			Token *memberToken = parser_consume( parser, TokenID::Identifier );
			std::string memberName = enumName + "." + memberToken->value.valueString;
			Value value;

			if ( parser->token->id == TokenID::Assign )
			{
				parser_consume( parser, TokenID::Assign );
				parser_ignore( parser, TokenID::NewLine );
				value = parser_parse_enum_value( parser, memberToken );
			}
			else
			{
				value = nextValue;
			}

			parser->scope.back().enums[ memberName ] = value;
			nextValue = value + static_cast<i32>( 1 );

			parser_ignore( parser, TokenID::NewLine );

			if ( parser->token->id == TokenID::Comma )
			{
				parser_consume( parser, TokenID::Comma );
				parser_ignore( parser, TokenID::NewLine );
			}
			else if ( parser->token->id != TokenID::BraceClose )
			{
				parser_fatal( RESULT_CODE_UNEXPECTED_TOKEN, "Expected ',' or '}}' in enum \"{}\".", enumName );
			}
		}

		parser_consume( parser, TokenID::BraceClose );
	}
	else if ( hasAssign )
	{
		Value value = parser_parse_enum_value( parser, nameToken );
		parser->scope.back().enums[ nameToken->value.valueString ] = value;
	}
	else
	{
		parser_fatal( RESULT_CODE_UNEXPECTED_TOKEN, "Expected '=' or '{{' after enum name \"{}\".", nameToken->value.valueString );
	}

	// Enum declarations only exist at parse time; keep an empty block so
	// statement lists can still contain a node.
	Node *node = new_node( parser, NodeID::Block, token );
	node->scope = -1;
	node->value = static_cast<i32>( 0 );
	return node;
}

static Node *parser_parse_codeblock( Parser *parser, Node *node, bool functionBLock = false, bool bindLidx = false )
{
	parser->scope.emplace_back( node, functionBLock );
	node->scope = parser_scope_depth( parser );
	if ( bindLidx )
	{
		parser_reserve_lidx( parser );
		parser_bind_lidx( parser );
	}

	Node *args = nullptr;
	if ( functionBLock )
		args = parser_parse_func_decl_args( parser, node );

	parser_parse_codeblock_contents( parser, node );
	parser_pop_scope( parser );

	return args;
}

static Node *parser_parse_keyword( Parser *parser )
{
	Token *token = parser_consume( parser, TokenID::Keyword );

	switch ( token->value.keywordID )
	{
	case KeywordID::Import:
		{
			Node *node = new_node( parser, NodeID::Import, token );
			Token *importToken = parser_consume( parser, TokenID::Identifier );
			Node *importId = new_node( parser, NodeID::Identifier, importToken );
			Node *targetId = importId;

			if ( parser->token->id == TokenID::GreaterThan )
			{
				parser_consume( parser, TokenID::GreaterThan );
				Token *aliasToken = parser_consume( parser, TokenID::Identifier );
				targetId = new_node( parser, NodeID::Identifier, aliasToken );
			}

			node->left = parser_index_identifier( parser, targetId, IdentifierType::Global, 0, true );
			node->right = importId;
			return node;
		}

	case KeywordID::Return:
		{
			Node *node = new_node( parser, NodeID::Return, token );
			if ( parser->token->id == TokenID::NewLine )
			{
				Node *returnNodeValue = new_node( parser, NodeID::Number, nullptr );
				returnNodeValue->value = 0;
				node->left = returnNodeValue;
			}
			else
			{
				node->left = parser_parse( parser );
			}
			return node;
		}

	case KeywordID::False:
		{
			Node *node = new_node( parser, NodeID::Number, token );
			node->value = 0;
			return node;
		}

	case KeywordID::True:
		{
			Node *node = new_node( parser, NodeID::Number, token );
			node->value = 1;
			return node;
		}

	case KeywordID::If:
		{
			Node *node = new_node( parser, NodeID::If, token );
			parser_consume( parser, TokenID::ParenOpen );
			Node *top = node;
			while ( node )
			{
				// condition
				node->left = parser_parse( parser );
				parser_ignore( parser, TokenID::NewLine );
				parser_consume( parser, TokenID::ParenClose );
				// if
				parser_parse_codeblock( parser, node );
				parser_ignore( parser, TokenID::NewLine );
				if ( parser->token->id == TokenID::Keyword && parser->token->value.keywordID == KeywordID::Else )
				{
					parser_consume( parser, TokenID::Keyword );
					if ( parser->token->id == TokenID::Keyword && parser->token->value.keywordID == KeywordID::If )
					{
						// else if
						token = parser_consume( parser, TokenID::Keyword );
						node->right = new_node( parser, NodeID::If, token );
						parser_consume( parser, TokenID::ParenOpen );
						node = node->right;
					}
					else
					{
						// else
						node->right = new_node( parser, NodeID::Block, nullptr );
						parser_parse_codeblock( parser, node->right );
						node = nullptr;
					}
				}
				else
				{
					break;
				}
			}
			return top;
		}

	case KeywordID::Print:
		{
			Node *node = new_node( parser, NodeID::Print, token );
			node->value = parser_parse_print_stream( parser );
			if ( parser->token->id != TokenID::NewLine )
			{
				bool paren = ( parser->token->id == TokenID::ParenOpen );
				if ( paren )
					parser_consume( parser, TokenID::ParenOpen );
				parser_ignore( parser, TokenID::NewLine );
				node->left = parser_parse( parser );
				while ( parser->token->id == TokenID::Comma )
				{
					parser_consume( parser, TokenID::Comma );
					node->children.push_back( parser_parse( parser ) );
					parser_ignore( parser, TokenID::NewLine );
				}
				parser_ignore( parser, TokenID::NewLine );
				if ( paren )
					parser_consume( parser, TokenID::ParenClose );
				return node;
			}
		}
		break;

	case KeywordID::Println:
		{
			Node *node = new_node( parser, NodeID::Println, token );
			node->value = parser_parse_print_stream( parser );
			if ( parser->token->id != TokenID::NewLine )
			{
				bool paren = ( parser->token->id == TokenID::ParenOpen );
				if ( paren )
					parser_consume( parser, TokenID::ParenOpen );
				parser_ignore( parser, TokenID::NewLine );
				node->left = parser_parse( parser );
				while ( parser->token->id == TokenID::Comma )
				{
					parser_consume( parser, TokenID::Comma );
					node->children.push_back( parser_parse( parser ) );
					parser_ignore( parser, TokenID::NewLine );
				}
				parser_ignore( parser, TokenID::NewLine );
				if ( paren )
					parser_consume( parser, TokenID::ParenClose );
				return node;
			}
			else
			{
				parser_consume( parser, TokenID::NewLine );
				return node;
			}
		}
		break;

	case KeywordID::Assert:
		{
			Node *node = new_node( parser, NodeID::Assert, token );
			parser_ignore( parser, TokenID::NewLine );
			node->left = parser_parse( parser );
			parser_ignore( parser, TokenID::NewLine );
			if ( parser->token->id == TokenID::Comma )
			{
				parser_consume( parser, TokenID::Comma );
				node->right = parser_parse( parser );
				while ( parser->token->id == TokenID::Comma )
				{
					parser_consume( parser, TokenID::Comma );
					node->children.push_back( parser_parse( parser ) );
				}
			}
			return node;
		}
		break;

	case KeywordID::For:
		{
			Node *node = new_node( parser, NodeID::ForNumberRange, token );
			parser->scope.emplace_back( node, false );
			node->scope = parser_scope_depth( parser );
			parser_reserve_lidx( parser );

			parser_consume( parser, TokenID::ParenOpen );
			bool namedLidx = parser_has_named_lidx( parser );
			if ( namedLidx )
				parser_parse_named_lidx( parser );
			node->left = parser_parse_identifier( parser, nullptr, IdentifierType::Local );
			parser_consume( parser, TokenID::Colon );

			Node *first = parser_parse( parser );

			if ( parser->token->id == TokenID::DoublePeriod )
			{
				parser_consume( parser, TokenID::DoublePeriod );
				node->type = NodeID::ForNumberRange;
				node->right = first;
				first->right = parser_parse( parser );
			}
			else
			{
				node->type = NodeID::ForOfIdentifier;
				node->right = first;

				if ( parser->token->id == TokenID::Comma )
				{
					parser_consume( parser, TokenID::Comma );
					Node *start = parser_parse( parser );
					if ( parser->token->id == TokenID::DoublePeriod )
					{
						parser_consume( parser, TokenID::DoublePeriod );
						node->type = NodeID::ForOfIdentifierRange;
					}
					else
					{
						parser_consume( parser, TokenID::Colon );
						node->type = NodeID::ForOfIdentifierRangeCount;
					}

					first->right = start;
					start->right = parser_parse( parser );
				}
			}

			parser_consume( parser, TokenID::ParenClose );
			if ( !namedLidx )
				parser_bind_lidx( parser );
			parser_parse_codeblock_contents( parser, node );
			parser_pop_scope( parser );
			return node;
		}
		break;

	case KeywordID::While:
		{
			Node *node = new_node( parser, NodeID::While, token );
			parser_consume( parser, TokenID::ParenOpen );
			node->left = parser_parse( parser );
			parser_consume( parser, TokenID::ParenClose );
			parser_parse_codeblock( parser, node, false, true );
			return node;
		}
		break;

	case KeywordID::Break:
		return new_node( parser, NodeID::Break, token );

	case KeywordID::Continue:
		return new_node( parser, NodeID::Continue, token );

	case KeywordID::Exit:
		{
			Node *node = new_node( parser, NodeID::Exit, token );
			bool paren = ( parser->token->id == TokenID::ParenOpen );
			if ( paren )
				parser_consume( parser, TokenID::ParenOpen );
			node->left = parser_parse( parser );
			if ( paren )
				parser_consume( parser, TokenID::ParenClose );
			return node;
		}

	case KeywordID::Sleep:
		return parser_parse_sleep( parser, token );

	case KeywordID::Enum:
		return parser_parse_enum( parser, token );

	default:
		break;
	}

	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected keyword token( {} ).", *parser->token );
}

static Node *parser_parse_struct_decl( Parser *parser )
{
	Token *token = parser_consume( parser, TokenID::BraceOpen );
	Node *node = new_node( parser, NodeID::CreateStruct, token );

	parser_ignore( parser, TokenID::NewLine );

	if ( parser->token->id != TokenID::BraceClose )
	{
		node->children.push_back( parser_parse_identifier_assign( parser, IdentifierType::StructMember, parser_scope_depth( parser ) ) );
		parser_ignore( parser, TokenID::NewLine );

		while ( parser->token->id == TokenID::Comma )
		{
			parser_consume( parser, TokenID::Comma );
			parser_ignore( parser, TokenID::NewLine );
			if ( parser->token->id == TokenID::BraceClose )
				break;
			node->children.push_back( parser_parse_identifier_assign( parser, IdentifierType::StructMember, parser_scope_depth( parser ) ) );
			parser_ignore( parser, TokenID::NewLine );
		}
	}

	parser_consume( parser, TokenID::BraceClose );

	return node;
}

static i32 parser_find_identifier( Parser *parser, Node *node, i32 *indexOut )
{
	i32 scopeIdx = static_cast<i32>( parser->scope.size() ) - 1;

	while ( scopeIdx >= 0 )
	{
		ParserScope &scope = parser->scope[ scopeIdx ];
		std::unordered_map<std::string, i32> &vars = scope.variables;

		if ( auto iter = vars.find( node->value.valueString ); iter != vars.end() )
		{
			*indexOut = iter->second;
			return scopeIdx;
		}

		if ( scope.functionBLock )
		{
			// globals should always be checked if they didn't already
			if ( scopeIdx == 0 )
				return -1;
			scopeIdx = 0;
			continue;
		}

		--scopeIdx;
	}

	return -1;
}

static Node *parser_index_identifier( Parser *parser, Node *node, IdentifierType identifierType, i32 depth, bool createIfMissing )
{
	// struct members cannot be indexed, they are map lookups in LWOs
	if ( identifierType == IdentifierType::StructMember )
		return node;

	if ( depth < 0 )
		depth = parser_scope_depth( parser );

	i32 scopeIdx = -1;
	i32 index = -1;

	if ( identifierType == IdentifierType::Local )
	{
		// Explicit local declarations always bind in the current scope.
		auto iter = parser->scope[ depth ].variables.find( node->value.valueString );
		if ( iter != parser->scope[ depth ].variables.end() )
		{
			scopeIdx = depth;
			index = iter->second;
		}
		else if ( createIfMissing )
		{
			scopeIdx = depth;
			index = static_cast<i32>( parser->scope[ depth ].variables.size() );
			parser->scope[ depth ].variables.insert( { node->value.valueString, index } );
		}
	}
	else if ( identifierType == IdentifierType::Global )
	{
		auto iter = parser->scope[ 0 ].variables.find( node->value.valueString );
		if ( iter != parser->scope[ 0 ].variables.end() )
		{
			scopeIdx = 0;
			index = iter->second;
		}
		else if ( createIfMissing )
		{
			scopeIdx = 0;
			index = static_cast<i32>( parser->scope[ 0 ].variables.size() );
			parser->scope[ 0 ].variables.insert( { node->value.valueString, index } );
		}
	}
	else
	{
		scopeIdx = parser_find_identifier( parser, node, &index );

		if ( scopeIdx == -1 && createIfMissing )
		{
			// Variables created at the top level are globals, everything
			// nested inside a block/function is local to that scope.
			identifierType = ( depth == 0 ? IdentifierType::Global : IdentifierType::Local );
			scopeIdx = ( identifierType == IdentifierType::Global ? 0 : depth );
			index = static_cast<i32>( parser->scope[ scopeIdx ].variables.size() );
			parser->scope[ scopeIdx ].variables.insert( { node->value.valueString, index } );
		}
	}

	if ( scopeIdx != -1 )
	{
		node->type = ( scopeIdx == 0 ? NodeID::GlobalIdentifier : NodeID::LocalIdentifier );
		node->scope = scopeIdx;
		node->value = index;
	}

	return node;
}

static Node *parser_parse_identifier_assign( Parser *parser, IdentifierType identifierType, i32 depth )
{
	Token *token = parser_consume( parser, TokenID::Identifier );
	Node *node = new_node( parser, NodeID::Identifier, token );

	node = parser_index_identifier( parser, node, identifierType, depth, true );
	
	switch ( parser->token->id )
	{
	case TokenID::Assign:
		{
			token = parser_consume( parser, TokenID::Assign );
			Node *assignment = new_node( parser, NodeID::Assignment, token );
			parser_ignore( parser, TokenID::NewLine );
			assignment->left = node;
			if ( parser->token->id == TokenID::BraceOpen )
				assignment->right = parser_parse_struct_decl( parser );
			else
				assignment->right = parser_parse( parser );
			return assignment;
		}
		break;

	case TokenID::ColonAssign:
		{
			token = parser_consume( parser, TokenID::ColonAssign );
			Node *declFunc = new_node( parser, NodeID::DeclFunc, token );
			declFunc->left = node;
			declFunc->right = parser_parse_codeblock( parser, declFunc, true );
			add_return_if_needed( parser, declFunc );
			return declFunc;
		}
		break;

	default:
		break;
	}

	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Assign expected. Instead of token( {} ).", *parser->token );
}

static Node *parse_parse_dot_access( Parser *parser, Node *node )
{
	Token *token;
	Node *idNode = node;

	while ( parser->token->id == TokenID::Period )
	{
		parser_consume( parser, TokenID::Period );
		parser_ignore( parser, TokenID::NewLine );

		if ( parser->token->id == TokenID::Identifier )
		{
			token = parser_consume( parser, TokenID::Identifier );

			switch ( idNode->type )
			{
			case NodeID::Identifier:
			case NodeID::CreateIdentifier:
			case NodeID::GlobalIdentifier:
			case NodeID::LocalIdentifier:
				idNode->children.push_back( new_node( parser, NodeID::Identifier, token ) );
				break;

			default:
				node = idNode;
				idNode = new_node( parser, NodeID::Identifier, token );
				idNode->left = node;
			}
		}
		else
		{
			parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected dot keyword token( {} ).", *parser->token );
		}
	}

	return idNode;
}

static BuiltinFunctionID parser_find_builtin_function( const std::string &name )
{
	auto iter = BUILTIN_FUNCTIONS_MAP.find( name );
	if ( iter != BUILTIN_FUNCTIONS_MAP.end() )
		return iter->second;

	return BuiltinFunctionID::Total;
}

static std::string parser_identifier_name( const Node *node )
{
	if ( node->token && node->token->value.type == ValueType::StringLiteral )
		return node->token->value.valueString;
	return node->value.valueString;
}

static std::string parser_build_builtin_function_name( Node *node )
{
	std::string name = parser_identifier_name( node );

	for ( Node *child : node->children )
	{
		name += '.';
		name += parser_identifier_name( child );
	}

	return name;
}

static Node *parser_parse_identifier_use( Parser *parser, Node *node, IdentifierType identifierType, i32 depth )
{
	bool createIfMissing = ( identifierType != IdentifierType::Unknown )
		|| parser->token->id == TokenID::Assign
		|| parser->token->id == TokenID::ColonAssign;

	node = parser_index_identifier( parser, node, identifierType, depth, createIfMissing );
	node = parse_parse_dot_access( parser, node );

	switch ( parser->token->id )
	{
	case TokenID::Assign:
		{
			if ( node->type == NodeID::Identifier )
			{
				if ( node->value.valueString == "self" )
					node->type = NodeID::CreateIdentifier;
				else
					node = parser_index_identifier( parser, node, IdentifierType::Global, 0, true );
			}
			Token *token = parser_consume( parser, TokenID::Assign );
			Node *assignment = new_node( parser, NodeID::Assignment, token );
			parser_ignore( parser, TokenID::NewLine );
			assignment->left = node;
			if ( parser->token->id == TokenID::BraceOpen )
				assignment->right = parser_parse_struct_decl( parser );
			else
				assignment->right = parser_parse( parser );
			return assignment;
		}
		break;

	case TokenID::ColonAssign:
		{
			if ( node->type == NodeID::Identifier )
			{
				if ( node->value.valueString == "self" )
					node->type = NodeID::CreateIdentifier;
				else
					node = parser_index_identifier( parser, node, IdentifierType::Global, 0, true );
			}
			Token *token = parser_consume( parser, TokenID::ColonAssign );
			Node *declFunc = new_node( parser, NodeID::DeclFunc, token );
			declFunc->left = node;
			declFunc->right = parser_parse_codeblock( parser, declFunc, true );
			add_return_if_needed( parser, declFunc );
			return declFunc;
		}
		break;

	case TokenID::ParenOpen:
		{
			if ( !node->children.empty()
				&& ( node->type == NodeID::Identifier || node->type == NodeID::GlobalIdentifier || node->type == NodeID::LocalIdentifier ) )
			{
				Node *member = node->children.back();
				BuiltinFunctionID builtin = BuiltinFunctionID::Total;

				if ( !node->left )
					builtin = parser_find_builtin_function( parser_build_builtin_function_name( node ) );

				if ( builtin == BuiltinFunctionID::Total )
					builtin = parser_find_builtin_function( member->value.valueString );

				if ( builtin != BuiltinFunctionID::Total )
				{
					node->children.pop_back();
					Node *indexed = new_node( parser, NodeID::IndexedFunction, member->token );
					indexed->value = static_cast<i32>( builtin );
					indexed->left = node;
					parser->nodeArena.destroy( member );
					node = indexed;
				}
			}

			Node *func = new_node( parser, NodeID::FunctionCall, parser->token );
			func->left = node;
			parser_parse_func_args( parser, func );
			node = func;
		}
		break;

	case TokenID::SquareOpen:
		{
			parser_consume( parser, TokenID::SquareOpen );
			parser_ignore( parser, TokenID::NewLine );
			Node *accessor = new_node( parser, NodeID::ArrayAccess, parser->token );
			accessor->left = node;
			accessor->right = parser_parse( parser );
			parser_ignore( parser, TokenID::NewLine );
			parser_consume( parser, TokenID::SquareClose );
			node = accessor;
		}
		break;

	case TokenID::MinusAssign:
	case TokenID::PlusAssign:
	case TokenID::DivideAssign:
	case TokenID::AsteriskAssign:
	case TokenID::AmpAssign:
	case TokenID::PipeAssign:
	case TokenID::HatAssign:
	case TokenID::PercentAssign:
		{
			Token *token = parser_consume( parser, parser->token->id );
			Node *op = new_node( parser, NodeID::AssignmentOp, token );
			op->left = node;
			op->right = parser_parse( parser );
			node = op;
		}
		break;

	default:
		break;
	}

	return node;
}

static Node *parser_parse_identifier( Parser *parser, Node **identiferNode, IdentifierType identifierType, i32 depth )
{
	if ( depth < 0 )
		depth = parser_scope_depth( parser );

	Token *token = parser_consume( parser, TokenID::Identifier );
	Node *node = new_node( parser, NodeID::Identifier, token );

	if ( identiferNode )
		*identiferNode = node;

	parser_ignore( parser, TokenID::NewLine );

	return parser_parse_identifier_use( parser, node, identifierType, depth );
}

static Node *parser_parse_stringliteral( Parser *parser )
{
	Token *token = parser_consume( parser, TokenID::StringLiteral );
	Node *node = new_node( parser, NodeID::StringLiteral, token );
	return node;
}

static Node *parser_parse_number( Parser *parser )
{
	Token *token = parser_consume( parser, TokenID::Number );
	Node *node = new_node( parser, NodeID::Number, token );
	return node;
}

static Node *parser_parse_minus( Parser *parser );
static Node *parser_parse_plus( Parser *parser );

static Node *parser_parse_unary_operand( Parser *parser )
{
	switch ( parser->token->id )
	{
	case TokenID::Minus: return parser_parse_minus( parser );
	case TokenID::Plus: return parser_parse_plus( parser );
	default: break;
	}

	return parser_parse_primary( parser );
}

static Node *parser_parse_minus( Parser *parser )
{
	Token *token = parser_consume( parser, TokenID::Minus );
	Node *node = new_node( parser, NodeID::UnaryOperation, token );
	node->left = parser_parse_unary_operand( parser );
	return node;
}

static Node *parser_parse_plus( Parser *parser )
{
	Token *token = parser_consume( parser, TokenID::Plus );
	Node *node = new_node( parser, NodeID::UnaryOperation, token );
	node->left = parser_parse_unary_operand( parser );
	return node;
}

static Node *parser_parse_divide( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected divide token( {} ).", *parser->token );
}

static Node *parser_parse_asterisk( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected asterisk token( {} ).", *parser->token );
}

static Node *parser_parse_tilde( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected tilde( token( {} ).", *parser->token );
}

static Node *parser_parse_amp( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected amp token( {} ).", *parser->token );
}

static Node *parser_parse_pipe( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected pipe token( {} ).", *parser->token );
}

static Node *parser_parse_hat( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected hat token( {} ).", *parser->token );
}

static Node *parser_parse_percent( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected percent token( {} ).", *parser->token );
}

static Node *parser_parse_exclamation( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected exclamation token( {} ).", *parser->token );
}

static Node *parser_parse_tildeassign( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected tildeassign token( {} ).", *parser->token );
}

static Node *parser_parse_ampassign( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected ampassign token( {} ).", *parser->token );
}

static Node *parser_parse_pipeassign( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected pipeassign token( {} ).", *parser->token );
}

static Node *parser_parse_hatassign( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected hatassign token( {} ).", *parser->token );
}

static Node *parser_parse_percentassign( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected percentassign token( {} ).", *parser->token );
}

static Node *parser_parse_exclamationassign( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected exclamationassign token( {} ).", *parser->token );
}

static Node *parser_parse_doubleamp( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected doubleamp token( {} ).", *parser->token );
}

static Node *parser_parse_doublepipe( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected doublepipe token( {} ).", *parser->token );
}

static Node *parser_parse_minusassign( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected minusassign token( {} ).", *parser->token );
}

static Node *parser_parse_plusassign( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected plusassign token( {} ).", *parser->token );
}

static Node *parser_parse_divideassign( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected divideassign token( {} ).", *parser->token );
}

static Node *parser_parse_asteriskassign( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected asteriskassign token( {} ).", *parser->token );
}

static Node *parser_parse_assign( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected assign token( {} ).", *parser->token );
}

static Node *parser_parse_doubleequal( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected doubleequal token( {} ).", *parser->token );
}

static Node *parser_parse_greaterthan( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected greaterthan token( {} ).", *parser->token );
}

static Node *parser_parse_greaterorequal( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected greaterorequal token( {} ).", *parser->token );
}

static Node *parser_parse_lesserthan( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected lesserthan token( {} ).", *parser->token );
}

static Node *parser_parse_lesserorequal( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected lesserorequal token( {} ).", *parser->token );
}

static Node *parser_parse_parenopen( Parser *parser )
{
	Token *token = parser_consume( parser, TokenID::ParenOpen );
	Node *node = new_node( parser, NodeID::Block, token );
	// Parenthesised expressions are not a lexical scope of their own.
	node->scope = -1;
	node->value = static_cast<i32>( 0 );

	parser_ignore( parser, TokenID::NewLine );

	while ( parser->token->id != TokenID::ParenClose )
	{
		node->children.push_back( parser_parse( parser ) );
		parser_ignore( parser, TokenID::NewLine );
	}

	parser_consume( parser, TokenID::ParenClose );
	parser_ignore( parser, TokenID::NewLine );

	return node;
}

static Node *parser_parse_parenclose( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected parenclose token( {} ).", *parser->token );
}

static Node *parser_parse_braceopen( Parser *parser )
{
	Node *node = new_node( parser, NodeID::Block, parser->token );
	parser_parse_codeblock( parser, node );
	return node;
}

static Node *parser_parse_braceclose( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected blockclose token( {} ).", *parser->token );
}

static Node *parser_parse_squareopen( Parser *parser )
{
	Token *token = parser_consume( parser, TokenID::SquareOpen );
	Node *node = new_node( parser, NodeID::CreateArray, token );

	parser_ignore( parser, TokenID::NewLine );

	if ( parser->token->id != TokenID::SquareClose )
	{
		node->children.push_back( parser_parse( parser ) );
		parser_ignore( parser, TokenID::NewLine );

		while ( parser->token->id == TokenID::Comma )
		{
			parser_consume( parser, TokenID::Comma );
			parser_ignore( parser, TokenID::NewLine );
			if ( parser->token->id == TokenID::SquareClose )
				break;
			node->children.push_back( parser_parse( parser ) );
			parser_ignore( parser, TokenID::NewLine );
		}
	}

	parser_consume( parser, TokenID::SquareClose );

	return node;
}

static Node *parser_parse_squareclose( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected squareclose token( {} ).", *parser->token );
}

static Node *parser_parse_period( Parser *parser )
{
	parser_consume( parser, TokenID::Period );
	if ( parser->token->id == TokenID::Identifier )
	{
		// global variables
		return parser_parse_identifier( parser, nullptr, IdentifierType::Global );
	}
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected period token( {} ).", *parser->token );
}

static Node *parser_parse_comma( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected comma token( {} ).", *parser->token );
}

static Node *parser_parse_colon( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected colon token( {} ).", *parser->token );
}

static Node *parser_parse_colonassign( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected colonassign token( {} ).", *parser->token );
}

static Node *parser_parse_semicolon( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected semicolon token( {} ).", *parser->token );
}

static Node *parser_parse_newline( Parser *parser )
{
	parser_consume( parser, TokenID::NewLine );
	return nullptr;
}

static Node *parser_parse_endoffile( Parser *parser )
{
	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected endoffile token( {} ).", *parser->token );
}

static Node *parser_parse_primary( Parser *parser )
{
	switch ( parser->token->id )
	{
	case TokenID::Keyword: return parser_parse_keyword( parser );
	case TokenID::Identifier:
		{
			const std::string &name = parser->token->value.valueString;
			const Value *enumValue = parser_find_enum( parser, name );
			if ( enumValue )
			{
				Token *token = parser_consume( parser, TokenID::Identifier );
				Node *node = new_node( parser, NodeID::Number, token );
				node->value = *enumValue;
				return node;
			}

			i32 tokenIndex = parser->tokenIndex;
			if ( tokenIndex + 2 < static_cast<i32>( parser->tokens.size() )
				&& parser->tokens[ tokenIndex + 1 ].id == TokenID::Period
				&& parser->tokens[ tokenIndex + 2 ].id == TokenID::Identifier )
			{
				std::string memberName = name + "." + parser->tokens[ tokenIndex + 2 ].value.valueString;
				const Value *memberValue = parser_find_enum( parser, memberName );
				if ( memberValue )
				{
					Token *token = parser_consume( parser, TokenID::Identifier );
					parser_consume( parser, TokenID::Period );
					parser_consume( parser, TokenID::Identifier );
					Node *node = new_node( parser, NodeID::Number, token );
					node->value = *memberValue;
					return node;
				}
			}

			return parser_parse_identifier( parser );
		}
	case TokenID::StringLiteral: return parser_parse_stringliteral( parser );
	case TokenID::Number: return parser_parse_number( parser );
	case TokenID::Minus: return parser_parse_minus( parser );
	case TokenID::Plus: return parser_parse_plus( parser );
	case TokenID::Divide: return parser_parse_divide( parser );
	case TokenID::Asterisk: return parser_parse_asterisk( parser );
	case TokenID::Tilde: return parser_parse_tilde( parser );
	case TokenID::Amp: return parser_parse_amp( parser );
	case TokenID::Pipe: return parser_parse_pipe( parser );
	case TokenID::Hat: return parser_parse_hat( parser );
	case TokenID::Percent: return parser_parse_percent( parser );
	case TokenID::Exclamation: return parser_parse_exclamation( parser );
	case TokenID::MinusAssign: return parser_parse_minusassign( parser );
	case TokenID::PlusAssign: return parser_parse_plusassign( parser );
	case TokenID::DivideAssign: return parser_parse_divideassign( parser );
	case TokenID::AsteriskAssign: return parser_parse_asteriskassign( parser );
	case TokenID::TildeAssign: return parser_parse_tildeassign( parser );
	case TokenID::AmpAssign: return parser_parse_ampassign( parser );
	case TokenID::PipeAssign: return parser_parse_pipeassign( parser );
	case TokenID::HatAssign: return parser_parse_hatassign( parser );
	case TokenID::PercentAssign: return parser_parse_percentassign( parser );
	case TokenID::ExclamationAssign: return parser_parse_exclamationassign( parser );
	case TokenID::DoubleAmp: return parser_parse_doubleamp( parser );
	case TokenID::DoublePipe: return parser_parse_doublepipe( parser );
	case TokenID::Assign: return parser_parse_assign( parser );
	case TokenID::DoubleAssign: return parser_parse_doubleequal( parser );
	case TokenID::GreaterThan: return parser_parse_greaterthan( parser );
	case TokenID::GreaterOrEqual: return parser_parse_greaterorequal( parser );
	case TokenID::LesserThan: return parser_parse_lesserthan( parser );
	case TokenID::LesserOrEqual: return parser_parse_lesserorequal( parser );
	case TokenID::ParenOpen: return parser_parse_parenopen( parser );
	case TokenID::ParenClose: return parser_parse_parenclose( parser );
	case TokenID::BraceOpen: return parser_parse_braceopen( parser );
	case TokenID::BraceClose: return parser_parse_braceclose( parser );
	case TokenID::SquareOpen: return parser_parse_squareopen( parser );
	case TokenID::SquareClose: return parser_parse_squareclose( parser );
	case TokenID::Period: return parser_parse_period( parser );
	case TokenID::Comma: return parser_parse_comma( parser );
	case TokenID::Colon: return parser_parse_colon( parser );
	case TokenID::ColonAssign: return parser_parse_colonassign( parser );
	case TokenID::SemiColon: return parser_parse_semicolon( parser );
	case TokenID::NewLine: return parser_parse_newline( parser );
	case TokenID::EndOfFile: return parser_parse_endoffile( parser );
	default: break;
	}

	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected parse token( {} ).", *parser->token );
}

static Node *parser_parse( Parser *parser )
{
	Node *node = parser_parse_primary( parser );
	if ( !node )
		return nullptr;
	return parser_parse_operator( parser, node );
}

static Node *parser_parse_top( Parser *parser )
{
	switch ( parser->token->id )
	{
	case TokenID::Keyword:
	case TokenID::Identifier:
	case TokenID::Minus:
	case TokenID::Plus:
	case TokenID::Divide:
	case TokenID::Asterisk:
	case TokenID::Tilde:
	case TokenID::Amp:
	case TokenID::Pipe:
	case TokenID::Hat:
	case TokenID::Percent:
	case TokenID::Exclamation:
	case TokenID::BraceOpen:
	case TokenID::BraceClose:
	case TokenID::NewLine:
	case TokenID::EndOfFile:
		return parser_parse( parser );
	default: break;
	}

	parser_fatal( RESULT_CODE_UNHANDLED_TOKEN_PARSING, "Unexpected parse token( {} ).", *parser->token );
}

void Parser::run( std::vector<Token> tokensIn )
{
	cleanup();

	tokens = std::move( tokensIn );
	tokenIndex = 0;
	token = &tokens[ tokenIndex ];
	root = new_node( this, NodeID::Entry, nullptr );

	// global scope
	scope.emplace_back( root );

	if ( false )
	{
		std::string tokensStr;
		std::format_to( std::back_inserter( tokensStr ), "[Tokens]\n" );
		for ( Token &t : tokens )
			std::format_to( std::back_inserter( tokensStr ), " {}\n", t );
		con::println( "{}", tokensStr );
	}

	Node *node;
	while ( token->id != TokenID::EndOfFile )
	{
		node = parser_parse_top( this );
		if ( node )
			root->children.push_back( node );
	}

	if ( root->children.empty() )
		parser_fatal( RESULT_CODE_EMPTY_SCRIPT, "Script is empty." );

	add_return_if_needed( this, root );
	fold_constants( this, root );

	parser_store_scope_variables( scope.back() );
}

void Parser::cleanup()
{
	scope.clear();

	nodeArena.clear();
	root = nullptr;

	tokens.clear();
	token = nullptr;
	tokenIndex = 0;
}