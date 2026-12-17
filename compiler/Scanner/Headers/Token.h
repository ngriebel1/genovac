#ifndef TOKEN_H_
#define TOKEN_H_

#include "Location.h"
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <variant>

/// <summary>
///     Represents a single token, usually scanned from a source string by
///       a scanner that specifies what lexemes should be tokens. A token consists 
///       of a `TokenType`, a raw lexeme string, a `Location` representing 
///       the location of the lexeme in the source string, and a variant 
///       which contains the token's literal value (if it is a literal token)
/// </summary>
/// <remarks>
///     <author> Nicholas J. Griebel </author>
/// </remarks>
class Token
{
public:
	enum class TokenType {
		// --- Control & Special ---
		EOFSYMBOL, INVALID, ERROR, EOL,
		CARET_CARET,

		// --- Keywords ---
		IF, ELSE, WHILE, FOR, DO,
		RETURN, BREAK, CONTINUE, FN,
		CLASS, SUPER, SUB, INHERITS,
		CONST, TEMPLATE, STATIC,
		DYNAMIC, OVERRIDE, NULLSYMBOL,
		AUTO, INCLUDE, TRUE, FALSE,
		TYPEOF, INSTANCEOF, THIS,
		PUBLIC, PRIVATE, PROTECTED,
		SWITCH, CASE, DEFAULT, YIELD,

		// --- Type names ---
		OBJECT, INT, FLOAT, DOUBLE,
		STRING, CHAR, BOOL, VOID, STRUCT,
		ENUM, LONG,

		// --- Arithmetic Operators ---
		PLUS,             // +
		MINUS,            // -
		STAR,             // *
		SLASH,            // /
		PERCENT,          // %
		PLUS_PLUS,        // ++
		MINUS_MINUS,      // --

		// --- Assignment Operators ---
		EQUAL,            // =
		PLUS_EQUAL,       // +=
		MINUS_EQUAL,      // -=
		STAR_EQUAL,       // *=
		SLASH_EQUAL,      // /=
		PERCENT_EQUAL,    // %=
		AMPERSAND_EQUAL,  // &=
		BAR_EQUAL,        // |=
		CARET_EQUAL,      // ^=
		LESS_LESS_EQUAL,  // <<=
		GREATER_GREATER_EQUAL, // >>=

		// --- Comparison Operators ---
		EQUAL_EQUAL,      // ==
		NOT_EQUAL,        // !=
		LESS,             // <
		GREATER,          // >
		LESS_EQUAL,       // <=
		GREATER_EQUAL,    // >=

		// --- Logical Operators ---
		NOT,              // !
		AND,              // &&
		OR,               // ||

		// --- Bitwise Operators ---
		AMPERSAND,        // &
		BAR,              // |
		CARET,            // ^
		TILDE,            // ~
		LESS_LESS,        // <<
		GREATER_GREATER,  // >>

		// --- Delimiters & Punctuation ---
		SEMICOLON,        // ;
		COMMA,            // ,
		DOT,              // . (Member access or method invocation)
		COLON,            // :
		DOUBLE_COLON,     // :: (Scope resolution)
		ARROW_DASH,       // -> (Commonly used for return type declarations)
		ARROW_EQUAL,      // => (Commonly used for lambdas or match expressions)
		QUESTION,         // ?

		// --- Grouping Symbols ---
		LEFT_PAREN,       // (
		RIGHT_PAREN,      // )
		LEFT_BRACE,       // {
		RIGHT_BRACE,      // }
		LEFT_BRACKET,     // [
		RIGHT_BRACKET,    // ]

		// --- Literals & Dynamic Identifiers ---
		IDENTIFIER,
		INTEGER_LITERAL,
		FLOAT_LITERAL,
		STRING_LITERAL,
		CHAR_LITERAL
	};

	inline static const std::unordered_map<std::string_view, TokenType> RESERVED_WORDS {
		// Keywords
		{"if",         TokenType::IF},
		{"else",       TokenType::ELSE},
		{"while",      TokenType::WHILE},
		{"for",        TokenType::FOR},
		{"do",         TokenType::DO},
		{"return",     TokenType::RETURN},
		{"break",      TokenType::BREAK},
		{"continue",   TokenType::CONTINUE},
		{"fn",         TokenType::FN},
		{"class",      TokenType::CLASS},
		{"super",      TokenType::SUPER},
		{"sub",        TokenType::SUB},
		{"inherits",   TokenType::INHERITS},
		{"const",      TokenType::CONST},
		{"template",   TokenType::TEMPLATE},
		{"static",     TokenType::STATIC},
		{"dynamic",    TokenType::DYNAMIC},
		{"override",   TokenType::OVERRIDE},
		{"null",       TokenType::NULLSYMBOL},
		{"auto",       TokenType::AUTO},
		{"include",    TokenType::INCLUDE},
		{"true",       TokenType::TRUE},
		{"false",      TokenType::FALSE},
		{"typeof",     TokenType::TYPEOF},
		{"instanceof", TokenType::INSTANCEOF},
		{"this",       TokenType::THIS},
		{"public",     TokenType::PUBLIC},
		{"private",    TokenType::PRIVATE},
		{"protected",  TokenType::PROTECTED},
		{"switch",     TokenType::SWITCH},
		{"case",       TokenType::CASE},
		{"default",    TokenType::DEFAULT},
		{"yield",      TokenType::YIELD},


		// Type names
		{"object",     TokenType::OBJECT},
		{"int",        TokenType::INT},
		{"float",      TokenType::FLOAT},
		{"double",     TokenType::DOUBLE},
		{"string",     TokenType::STRING},
		{"char",       TokenType::CHAR},
		{"bool",       TokenType::BOOL},
		{"void",       TokenType::VOID},
		{"struct",     TokenType::STRUCT},
		{"enum",       TokenType::ENUM},
		{"long",       TokenType::LONG},
	};

	static constexpr std::string_view typeToString( const TokenType type )
	{
		switch (type)
		{
				// Control and special
			case TokenType::EOFSYMBOL:      return "EOFSYMBOL";
			case TokenType::INVALID:        return "INVALID";
			case TokenType::ERROR:          return "ERROR";
			case TokenType::EOL:            return "EOL";
			case TokenType::CARET_CARET:	return "CARET_CARET";
				
				// Keywords
			case TokenType::IF:             return "IF";
			case TokenType::ELSE:           return "ELSE";
			case TokenType::WHILE:          return "WHILE";
			case TokenType::FOR:            return "FOR";
			case TokenType::DO:             return "DO";
			case TokenType::RETURN:         return "RETURN";
			case TokenType::BREAK:          return "BREAK";
			case TokenType::CONTINUE:       return "CONTINUE";
			case TokenType::FN:             return "FN";
			case TokenType::CLASS:          return "CLASS";
			case TokenType::SUPER:          return "SUPER";
			case TokenType::SUB:            return "SUB";
			case TokenType::INHERITS:       return "INHERITS";
			case TokenType::CONST:          return "CONST";
			case TokenType::TEMPLATE:       return "TEMPLATE";
			case TokenType::STATIC:         return "STATIC";
			case TokenType::DYNAMIC:        return "DYNAMIC";
			case TokenType::OVERRIDE:       return "OVERRIDE";
			case TokenType::NULLSYMBOL:     return "NULLSYMBOL";
			case TokenType::AUTO:           return "AUTO";
			case TokenType::INCLUDE:        return "INCLUDE";
			case TokenType::TRUE:           return "TRUE";
			case TokenType::FALSE:          return "FALSE";
			case TokenType::TYPEOF:         return "TYPEOF";
			case TokenType::INSTANCEOF:     return "INSTANCEOF";
			case TokenType::THIS:           return "THIS";
			case TokenType::PUBLIC:         return "PUBLIC";
			case TokenType::PRIVATE:        return "PRIVATE";
			case TokenType::PROTECTED:      return "PROTECTED";

				// Switch Keywords
			case TokenType::SWITCH:			return "SWITCH";
			case TokenType::CASE:			return "CASE";
			case TokenType::DEFAULT:		return "DEFAULT";
			case TokenType::YIELD:			return "YIELD";

				// Type names
			case TokenType::OBJECT:         return "OBJECT";
			case TokenType::INT:            return "INT";
			case TokenType::FLOAT:          return "FLOAT";
			case TokenType::DOUBLE:         return "DOUBLE";
			case TokenType::STRING:         return "STRING";
			case TokenType::CHAR:           return "CHAR";
			case TokenType::BOOL:           return "BOOL";
			case TokenType::VOID:           return "VOID";
			case TokenType::STRUCT:         return "STRUCT";
			case TokenType::ENUM:           return "ENUM";
			case TokenType::LONG:           return "LONG";

				// Arithmetic operators
			case TokenType::PLUS:           return "PLUS";
			case TokenType::MINUS:          return "MINUS";
			case TokenType::STAR:           return "STAR";
			case TokenType::SLASH:          return "SLASH";
			case TokenType::PERCENT:        return "PERCENT";
			case TokenType::PLUS_PLUS:      return "PLUS_PLUS";
			case TokenType::MINUS_MINUS:    return "MINUS_MINUS";

				// Assignment operators
			case TokenType::EQUAL:                    return "EQUAL";
			case TokenType::PLUS_EQUAL:               return "PLUS_EQUAL";
			case TokenType::MINUS_EQUAL:              return "MINUS_EQUAL";
			case TokenType::STAR_EQUAL:               return "STAR_EQUAL";
			case TokenType::SLASH_EQUAL:              return "SLASH_EQUAL";
			case TokenType::PERCENT_EQUAL:            return "PERCENT_EQUAL";
			case TokenType::AMPERSAND_EQUAL:          return "AMPERSAND_EQUAL";
			case TokenType::BAR_EQUAL:                return "BAR_EQUAL";
			case TokenType::CARET_EQUAL:              return "CARET_EQUAL";
			case TokenType::LESS_LESS_EQUAL:          return "LESS_LESS_EQUAL";
			case TokenType::GREATER_GREATER_EQUAL:    return "GREATER_GREATER_EQUAL";

				// Comparison operators
			case TokenType::EQUAL_EQUAL:    return "EQUAL_EQUAL";
			case TokenType::NOT_EQUAL:      return "NOT_EQUAL";
			case TokenType::LESS:           return "LESS";
			case TokenType::GREATER:        return "GREATER";
			case TokenType::LESS_EQUAL:     return "LESS_EQUAL";
			case TokenType::GREATER_EQUAL:  return "GREATER_EQUAL";

				// Logical operators
			case TokenType::NOT:            return "NOT";
			case TokenType::AND:            return "AND";
			case TokenType::OR:             return "OR";

				// Bitwise operators
			case TokenType::AMPERSAND:      return "AMPERSAND";
			case TokenType::BAR:            return "BAR";
			case TokenType::CARET:          return "CARET";
			case TokenType::TILDE:          return "TILDE";
			case TokenType::LESS_LESS:      return "LESS_LESS";
			case TokenType::GREATER_GREATER:return "GREATER_GREATER";

				// Delimiters and punctuation
			case TokenType::SEMICOLON:      return "SEMICOLON";
			case TokenType::COMMA:          return "COMMA";
			case TokenType::DOT:            return "DOT";
			case TokenType::COLON:          return "COLON";
			case TokenType::DOUBLE_COLON:   return "DOUBLE_COLON";
			case TokenType::ARROW_DASH:     return "ARROW_DASH";
			case TokenType::ARROW_EQUAL:    return "ARROW_EQUAL";
			case TokenType::QUESTION:       return "QUESTION";

				// Grouping symbols
			case TokenType::LEFT_PAREN:     return "LEFT_PAREN";
			case TokenType::RIGHT_PAREN:    return "RIGHT_PAREN";
			case TokenType::LEFT_BRACE:     return "LEFT_BRACE";
			case TokenType::RIGHT_BRACE:    return "RIGHT_BRACE";
			case TokenType::LEFT_BRACKET:   return "LEFT_BRACKET";
			case TokenType::RIGHT_BRACKET:  return "RIGHT_BRACKET";

				// Literals and dynamic identifiers
			case TokenType::IDENTIFIER:     return "IDENTIFIER";
			case TokenType::INTEGER_LITERAL:return "INTEGER_LITERAL";
			case TokenType::FLOAT_LITERAL:  return "FLOAT_LITERAL";
			case TokenType::STRING_LITERAL: return "STRING_LITERAL";
			case TokenType::CHAR_LITERAL:   return "CHAR_LITERAL";
		}

		return "UNKNOWN";
	}

	// Variant definition for literal values
	using LiteralValue = std::variant<
		std::monostate,
		char, int, long,
		float, double,
		std::string, bool,
		long long
	>;

private:
	TokenType        type;
	std::string      lexeme;
	Location         at;
	LiteralValue     literal;

public:
	Token( const TokenType TYPE, const std::string_view LEXEME, const Location& AT,
		LiteralValue LITERAL = std::monostate {} )
		: type( TYPE ), lexeme( LEXEME ), at( AT ), literal( std::move( LITERAL ) )
	{
		if (at.getLength() == 0)
		{
			at.setLength( lexeme.length() );
		}
	}

	[[nodiscard]] std::string toString() const
	{
		return "[TYPE: " + std::string( typeToString( type ) )
			+ " - LOCATION: Line " + std::to_string( at.getLine() )
			+ ", Char " + std::to_string( at.getChar() )
			+ " ] Lexeme = \"" + std::string( getLexeme() ) + "\"";
	}

	[[nodiscard]] Location getLocation() const noexcept {
		return this->at;
	}
	[[nodiscard]] int getLine() const noexcept {
		return this->at.getLine();
	}
	[[nodiscard]] int getChar() const noexcept {
		return this->at.getChar();
	}

	[[nodiscard]] TokenType getType() const noexcept {
		return type;
	}
	[[nodiscard]] const LiteralValue& getLiteral() const noexcept {
		return literal;
	}
	[[nodiscard]] std::string_view getLexeme() const noexcept {
		return lexeme;
	}
};

#endif
