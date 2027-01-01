
#pragma once

struct KeywordType
{
	KeywordID id;
	const char *name;
	const char *identifier;
};

[[nodiscard]] const KeywordType *get_keyword( const char *keyword );
[[nodiscard]] const KeywordType *get_keyword( const std::string &keyword );

constexpr KeywordType Keywords[] =
{
	{
		.id = KeywordID::Import,
		.name = "Import",
		.identifier = "import",
	},
	{
		.id = KeywordID::Return,
		.name = "Return",
		.identifier = "return",
	},
	{
		.id = KeywordID::False,
		.name = "False",
		.identifier = "false",
	},
	{
		.id = KeywordID::True,
		.name = "True",
		.identifier = "true",
	},
	{
		.id = KeywordID::If,
		.name = "If",
		.identifier = "if",
	},
	{
		.id = KeywordID::Else,
		.name = "Else",
		.identifier = "else",
	},
	{
		.id = KeywordID::Print,
		.name = "Print",
		.identifier = "print",
	},
	{
		.id = KeywordID::Println,
		.name = "Println",
		.identifier = "println",
	},
	{
		.id = KeywordID::Assert,
		.name = "Assert",
		.identifier = "assert",
	},
	{
		.id = KeywordID::For,
		.name = "For",
		.identifier = "for",
	},
	{
		.id = KeywordID::While,
		.name = "While",
		.identifier = "while",
	},
	{
		.id = KeywordID::Break,
		.name = "Break",
		.identifier = "break",
	},
	{
		.id = KeywordID::Continue,
		.name = "Continue",
		.identifier = "continue",
	},
	{
		.id = KeywordID::Exit,
		.name = "Exit",
		.identifier = "exit",
	},
	{
		.id = KeywordID::Sleep,
		.name = "Sleep",
		.identifier = "sleep",
	},
	{
		.id = KeywordID::Enum,
		.name = "Enum",
		.identifier = "enum",
	},
};

struct TokenType
{
	TokenID id;
	const char *name;
	const char *symbol;
};

constexpr TokenType TokenTypes[] =
{
	{
		.id = TokenID::Keyword,
		.name = "Keyword",
		.symbol = nullptr,
	},
	{
		.id = TokenID::Identifier,
		.name = "Identifier",
		.symbol = nullptr,
	},
	{
		.id = TokenID::StringLiteral,
		.name = "StringLiteral",
		.symbol = nullptr,
	},
	{
		.id = TokenID::Number,
		.name = "Number",
		.symbol = nullptr,
	},
	{
		.id = TokenID::Minus,
		.name = "Minus",
		.symbol = "-",
	},
	{
		.id = TokenID::Plus,
		.name = "Plus",
		.symbol = "+",
	},
	{
		.id = TokenID::Divide,
		.name = "Divide",
		.symbol = "/",
	},
	{
		.id = TokenID::Asterisk,
		.name = "Asterisk",
		.symbol = "*",
	},
	{
		.id = TokenID::Tilde,
		.name = "Tilde",
		.symbol = "~",
	},
	{
		.id = TokenID::Amp,
		.name = "Amp",
		.symbol = "&",
	},
	{
		.id = TokenID::Pipe,
		.name = "Pipe",
		.symbol = "|",
	},
	{
		.id = TokenID::Hat,
		.name = "Hat",
		.symbol = "^",
	},
	{
		.id = TokenID::Percent,
		.name = "Percent",
		.symbol = "%",
	},
	{
		.id = TokenID::Exclamation,
		.name = "Exclamation",
		.symbol = "!",
	},
	{
		.id = TokenID::MinusAssign,
		.name = "MinusAssign",
		.symbol = "-=",
	},
	{
		.id = TokenID::PlusAssign,
		.name = "PlusAssign",
		.symbol = "+=",
	},
	{
		.id = TokenID::DivideAssign,
		.name = "DivideAssign",
		.symbol = "/=",
	},
	{
		.id = TokenID::AsteriskAssign,
		.name = "AsteriskAssign",
		.symbol = "*=",
	},
	{
		.id = TokenID::TildeAssign,
		.name = "TildeAssign",
		.symbol = "~=",
	},
	{
		.id = TokenID::AmpAssign,
		.name = "AmpAssign",
		.symbol = "&=",
	},
	{
		.id = TokenID::PipeAssign,
		.name = "PipeAssign",
		.symbol = "|=",
	},
	{
		.id = TokenID::HatAssign,
		.name = "HatAssign",
		.symbol = "^=",
	},
	{
		.id = TokenID::PercentAssign,
		.name = "PercentAssign",
		.symbol = "%=",
	},
	{
		.id = TokenID::ExclamationAssign,
		.name = "ExclamationAssign",
		.symbol = "!=",
	},
	{
		.id = TokenID::DoubleAmp,
		.name = "DoubleAmp",
		.symbol = "&&",
	},
	{
		.id = TokenID::DoublePipe,
		.name = "DoublePipe",
		.symbol = "||",
	},
	{
		.id = TokenID::Assign,
		.name = "Assign",
		.symbol = "=",
	},
	{
		.id = TokenID::DoubleAssign,
		.name = "DoubleAssign",
		.symbol = "==",
	},
	{
		.id = TokenID::GreaterThan,
		.name = "GreaterThan",
		.symbol = ">",
	},
	{
		.id = TokenID::GreaterOrEqual,
		.name = "GreaterOrEqual",
		.symbol = ">=",
	},
	{
		.id = TokenID::LesserThan,
		.name = "LesserThan",
		.symbol = "<",
	},
	{
		.id = TokenID::LesserOrEqual,
		.name = "LesserOrEqual",
		.symbol = "<=",
	},
	{
		.id = TokenID::ParenOpen,
		.name = "ParenOpen",
		.symbol = "(",
	},
	{
		.id = TokenID::ParenClose,
		.name = "ParenClose",
		.symbol = ")",
	},
	{
		.id = TokenID::BraceOpen,
		.name = "BraceOpen",
		.symbol = "{",
	},
	{
		.id = TokenID::BraceClose,
		.name = "BraceClose",
		.symbol = "}",
	},
	{
		.id = TokenID::SquareOpen,
		.name = "SquareOpen",
		.symbol = "[",
	},
	{
		.id = TokenID::SquareClose,
		.name = "SquareClose",
		.symbol = "]",
	},
	{
		.id = TokenID::Period,
		.name = "Period",
		.symbol = ".",
	},
	{
		.id = TokenID::DoublePeriod,
		.name = "DoublePeriod",
		.symbol = "..",
	},
	{
		.id = TokenID::Comma,
		.name = "Comma",
		.symbol = ",",
	},
	{
		.id = TokenID::Colon,
		.name = "Colon",
		.symbol = ":",
	},
	{
		.id = TokenID::ColonAssign,
		.name = "ColonAssign",
		.symbol = ":=",
	},
	{
		.id = TokenID::SemiColon,
		.name = "SemiColon",
		.symbol = ";",
	},
	{
		.id = TokenID::Backtick,
		.name = "Backtick",
		.symbol = "`",
	},
	{
		.id = TokenID::NewLine,
		.name = "NewLine",
		.symbol = "\\n",
	},
	{
		.id = TokenID::EndOfFile,
		.name = "EndOfFile",
		.symbol = nullptr,
	},
};