#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "Headers\Location.h"
#include "Headers\Scanner.h"
#include "..\Exceptions\ScannerException.h"
#include "Headers\SourceReader.h"
#include "Headers\Token.h"

// A simple preprocessor definition to simplify a repeating statement
#define RAW_LEXEME reader.getSource().substr(tokenStart.getIndex(), reader.getCurrentIndex() - tokenStart.getIndex())

double Scanner::scanNumber( const Location& start )
{
	bool isfloat = false;

	std::string number( 1, reader.previous() );

	size_t tokenSize = 1;

	// Continue to retrieve digits or '.'
	while (!reader.isAtEnd() && (reader.isNumber() || reader.isDecimal()))
	{
		++tokenSize;

		if (reader.peek() == '.')
		{
			if (isfloat)
			{
				// Two decimals discovered -- throw an exception
				throw ScannerException(
					"Extraneous decimal found at",
					reader,

					Location(
						start.getLine(),
						start.getChar(),
						start.getIndex(),
						tokenSize
					)
				);
			}

			const char tmp = reader.get();

			// floating point number with decimal
			// but no numbers after decimal
			if (!reader.isNumber())
			{
				throw ScannerException(
					"Malformed floating-point literal at",
					reader,

					Location(
						start.getLine(),
						start.getChar(),
						start.getIndex(),
						tokenSize
					)
				);
			}

			// Everything looks good - append the decimal
			number.append( std::string() + tmp );
			isfloat = true;
		}
		else
		{
			// Just a regular digit - append it
			number.append( std::string() + reader.get() );
		}
	}

	if (!isfloat)
	{
		return 0.0;
	}

	try
	{
		// Attempt a string to double conversion
		return std::stod( number );
	}
	catch (const std::out_of_range&)
	{
		// Catch out-of-range exceptions
		throw ScannerException(
			"Number literal out of range at",
			reader,

			Location(
				start.getLine(),
				start.getChar(),
				start.getIndex(),
				tokenSize
			)
		);
	}
}


char Scanner::scanChar()
{
	// Get our starting location for exception readouts
	Location start = reader.getLocation();
	size_t tokenSize = 0;

	// Default initialization of an empty char, ''
	if (!reader.isAtEnd() && reader.peek() == '\'')
	{
		start.setLength( ++tokenSize );
		reader.advance();
		return '0';
	}

	if (!reader.isAtEnd())
	{
		if (reader.peek() == '\\')
		{
			++tokenSize;
			reader.advance();

			switch (reader.peek())
			{
				case 'n':
					++tokenSize;
					reader.advance();

					if (reader.peek() == '\'')
					{
						// Handle the trailing quote first
						start.setLength( tokenSize );
						reader.advance();
						return '\n';
					}

					break;

				case 't':
					++tokenSize;
					reader.advance();
					if (reader.peek() == '\'')
					{
						// Handle the trailing quote first
						start.setLength( tokenSize );
						reader.advance();
						return '\t';
					}

					break;

				case '\'':
					++tokenSize;
					reader.advance();
					if (reader.peek() == '\'')
					{
						// Handle the trailing quote first
						start.setLength( tokenSize );
						reader.advance();
						return '\'';
					}

					break;
				case '\\':
					++tokenSize;
					reader.advance();
					if (reader.peek() == '\'')
					{
						// Handle the trailing quote first
						start.setLength( tokenSize );
						reader.advance();
						return '\\';
					}

					break;
				default:
					// Unknown escape sequence found -- throw exception
					throw ScannerException(
						std::string( "Unknown escape sequence '\\" ) + reader.peek() + "' at",
						reader,

						Location(
							start.getLine(),
							start.getChar(),
							start.getIndex(),
							tokenSize + (reader.isAtEnd() ? 0 : 1)
						)
					);
			}

			while (!reader.isNewline() && !reader.isAtEnd())
			{
				++tokenSize;
				reader.advance();
				if (reader.peek() == '\'')
				{
					throw ScannerException(
						"Malformed character literal starting at",
						reader,

						Location(
							start.getLine(),
							start.getChar(),
							start.getIndex(),
							tokenSize
						)
					);
				}
			}

			throw ScannerException(
				"Unterminated char literal at",
				reader,

				Location(
					start.getLine(),
					start.getChar(),
					start.getIndex(),
					tokenSize
				)
			);
		}

		// There was no control char, process regularly
		const char c = reader.get();
		++tokenSize;
		if (!reader.isAtEnd() && reader.peek() == '\'')
		{
			start.setLength( tokenSize );
			reader.advance();
			return c;
		}

		// For the sake of categorizing what kind of problem
		// we are, continue to consume characters until we
		// either reach the end of the line, or the terminating '
		while (!reader.isNewline() && !reader.isAtEnd())
		{
			++tokenSize;
			reader.advance();
			if (reader.peek() == '\'')
			{
				throw ScannerException(
					"Malformed character literal starting at",
					reader,

					Location(
						start.getLine(),
						start.getChar(),
						start.getIndex(),
						tokenSize
					)
				);
			}
		}
	}

	throw ScannerException(
		"Unterminated char literal at",
		reader,

		Location(
			start.getLine(),
			start.getChar(),
			start.getIndex(),
			tokenSize
		)
	);
}

// Add a doxygen comment here
std::string Scanner::scanString()
{
	Location startLocation = reader.getLocation();
	size_t tokenLength = 0;
	std::string literal;

	while (!reader.isAtEnd() && !reader.isNewline())
	{
		switch (reader.peek())
		{
			case '\\':
			{
				const Location escapeStart = reader.getLocation();
				++tokenLength;
				reader.advance();
				switch (reader.peek())
				{
					case 'n':
						++tokenLength;
						literal += '\n';
						reader.advance();
						break;
					case 't':
						++tokenLength;
						literal += '\t';
						reader.advance();
						break;
					case 'r':
						++tokenLength;
						literal += '\r';
						reader.advance();
						break;
					case 'b':
						++tokenLength;
						literal += '\b';
						reader.advance();
						break;
					case '"':
						++tokenLength;
						literal += reader.get();
						break;
					case '\\':
						++tokenLength;
						literal += reader.get();
						break;
					default:
						const std::size_t escapeLength = reader.isAtEnd() ? 1 : 2;
						const Location errorLocation(
							escapeStart.getLine(),
							escapeStart.getChar(),
							escapeStart.getIndex(),
							escapeLength
						);

						throw ScannerException(
							"Unknown escape character at",
							reader,
							errorLocation
						);
				}
				break;
			}

			case '"':
				reader.advance();
				return literal;

			default:
				literal += reader.get();
				++tokenLength;
				break;
		}
	}

	// Unterminated string literal -- throw an exception
	startLocation.setLength( tokenLength );
	throw ScannerException(
		"Unterminated string literal starting at",
		reader,
		startLocation
	);
}

// Add an XML comment here
std::vector<Token> Scanner::scanLine()
{
	if (alreadyScanned())
	{
		throw ScannerException(
			"Source has already been scanned",
			reader,
			Location( 1, 1, 0 )
		);
	}

	std::vector<Token> tokenList {};
	int literalStart = 0;
	int literalEnd = 0;

	while (true)
	{
		// Get our token components ready for the switch statement
		Token::TokenType type;
		std::string_view lexeme;
		Token::LiteralValue literal;

		// Skip all whitespaces while we're not at the end of the string
		while (!reader.isAtEnd() && reader.isSpace())
		{
			reader.advance();
		}

		// Simply return the tokenList if we're at the end of the string
		if (reader.isAtEnd())
		{
			return tokenList;
		}

		// Return tokenList on newlines (after skipping the newline)
		if (reader.isNewline())
		{
			reader.advance();
			return tokenList;
		}

		// Get the starting location as a Location object
		Location tokenStart = reader.getLocation();

		// PRIMARY LEX SWITCH
		// Symbol Determinations occur here
		switch (char c = reader.get())
		{
			// *------------*-------------*-------------*
			//  ARITHMETIC OPERATORS
			// *------------*-------------*-------------*
				// ADD
			case '+':
				// '+=' Token
				if (reader.peek() == '=')
				{
					reader.advance();	// Consume the equals

					type = Token::TokenType::PLUS_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '++' Token
				if (reader.peek() == '+')
				{
					reader.advance();	// Consume the plus

					type = Token::TokenType::PLUS_PLUS;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '+' Token
				type = Token::TokenType::PLUS;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// SUBTRACT
			case '-':
				// '-=' Token
				if (reader.peek() == '=')
				{
					reader.advance();	// Consume the trailing equals

					type = Token::TokenType::MINUS_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '--' Token
				if (reader.peek() == '-')
				{
					reader.advance();	// Consume the trailing minus

					type = Token::TokenType::MINUS_MINUS;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '->' Token
				if (reader.peek() == '>')
				{
					reader.advance();	// Consume the trailing char

					type = Token::TokenType::ARROW_DASH;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '-' Token
				type = Token::TokenType::MINUS;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// MULTIPLY
			case '*':
				// '*=' Token
				if (reader.peek() == '=')
				{
					reader.advance();	// Consume the trailing Equal

					type = Token::TokenType::STAR_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '*' Token
				type = Token::TokenType::STAR;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// FORWARD SLASH
			case '/':
				// '/=' Token
				if (reader.peek() == '=')
				{
					reader.advance();	// Consume the trailing equal

					type = Token::TokenType::SLASH_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '//' Single-Line Comment
				if (reader.peek() == '/')
				{
					// Consume the leading '/' (in '//')
					reader.advance();

					// Consume all characters for the rest of the line
					while (!reader.isAtEnd() && !reader.isNewline())
					{
						reader.advance();
					}

					// If it's the end of a line and not the end 
					// of the source string, consume the newline
					if (reader.isNewline())
					{
						reader.advance();
					}

					// Return the tokenList regardless of
					// whether newline or isAtEnd
					return tokenList;
				}

				// '/*' Block/Multi-Line Comment
				if (reader.peek() == '*')
				{
					while (!reader.isAtEnd())
					{
						reader.advance();

						if (reader.peek() == '*')
						{
							reader.advance();
							if (reader.peek() == '/')
							{
								// End of comment marker detected
								reader.advance();
								return tokenList;
							}
						}
					}

					throw ScannerException(
						"Unterminated block comment starting at",
						reader,
						tokenStart
					);
				}

				// '/' Token
				type = Token::TokenType::SLASH;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// PERCENT
			case '%':
				// '%=' Token
				if (reader.peek() == '=')
				{
					reader.advance();	// Consume the trailing equal

					type = Token::TokenType::PERCENT_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '%' Token
				type = Token::TokenType::PERCENT;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// EQUALS
			case '=':
				// '==' Token
				if (reader.peek() == '=')
				{
					reader.advance();

					type = Token::TokenType::EQUAL_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				if (reader.peek() == '>')
				{
					reader.advance();

					type = Token::TokenType::ARROW_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '=' Token
				type = Token::TokenType::EQUAL;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// *------------*-------------*-------------*
				//  LOGICAL / BITWISE / COMPARISON OPERATORS
				// *------------*-------------*-------------*

				// NOT
			case '!':
				// '!=' Token
				if (reader.peek() == '=')
				{
					reader.advance();

					type = Token::TokenType::NOT_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				type = Token::TokenType::NOT;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};
				break;

				// AMPERSAND
			case '&':
				// '&=' Token
				if (reader.peek() == '=')
				{
					reader.advance();

					type = Token::TokenType::AMPERSAND_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '&&' Token
				if (reader.peek() == '&')
				{
					reader.advance();

					type = Token::TokenType::AND;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '&' Token
				type = Token::TokenType::AMPERSAND;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// BAR
			case '|':
				// '|=' Token
				if (reader.peek() == '=')
				{
					reader.advance();

					type = Token::TokenType::BAR_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '||' Token
				if (reader.peek() == '|')
				{
					reader.advance();

					type = Token::TokenType::OR;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '|' Token
				type = Token::TokenType::BAR;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// CARET
			case '^':
				// '^=' Token
				if (reader.peek() == '=')
				{
					reader.advance();

					type = Token::TokenType::CARET_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}
				
				// '^^' Token
				if (reader.peek() == '^')
				{
					reader.advance();

					type = Token::TokenType::CARET_CARET;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '^' Token
				type = Token::TokenType::CARET;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// TILDE
			case '~':
				// '~' Token
				type = Token::TokenType::TILDE;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// LESS
			case '<':
				// '<=' Token
				if (reader.peek() == '=')
				{
					reader.advance();

					type = Token::TokenType::LESS_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '<<' Token || '<<=' Token
				if (reader.peek() == '<')
				{
					reader.advance();

					// '<<=' Token
					if (reader.peek() == '=')
					{
						reader.advance();

						type = Token::TokenType::LESS_LESS_EQUAL;
						lexeme = RAW_LEXEME;
						literal = std::monostate {};

						break;
					}

					// '<<' Token
					type = Token::TokenType::LESS_LESS;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '<' Token
				type = Token::TokenType::LESS;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// GREATER
			case '>':
				// '>=' Token
				if (reader.peek() == '=')
				{
					reader.advance();

					type = Token::TokenType::GREATER_EQUAL;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '>>' Token || '>>=' Token
				if (reader.peek() == '>')
				{
					reader.advance();

					// '>>=' Token
					if (reader.peek() == '=')
					{
						reader.advance();

						type = Token::TokenType::GREATER_GREATER_EQUAL;
						lexeme = RAW_LEXEME;
						literal = std::monostate {};

						break;
					}

					// '>>' Token
					type = Token::TokenType::GREATER_GREATER;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// '>' Token
				type = Token::TokenType::GREATER;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// *------------*-------------*-------------*
				//  DELIMITERS / PUNCTUATIONS
				// *------------*-------------*-------------*

				// DOUBLE QUOTE (STRING)
			case '"':
				// Make sure we do not include the opening and
				// closing double quotes in the lexeme string
				literalStart = reader.getCurrentIndex();
				literal = std::string( scanString() );
				literalEnd = reader.getCurrentIndex() - 1;
				tokenStart.setLength( reader.getCurrentIndex() - tokenStart.getIndex() );

				type = Token::TokenType::STRING_LITERAL;
				lexeme = reader.getSource().substr( literalStart, literalEnd - literalStart );

				break;

				// SINGLE QUOTE (CHAR)
			case '\'':
				literalStart = reader.getCurrentIndex();
				literal = scanChar();
				literalEnd = reader.getCurrentIndex() - 1;
				tokenStart.setLength( reader.getCurrentIndex() - tokenStart.getIndex() );

				type = Token::TokenType::CHAR_LITERAL;
				lexeme = reader.getSource().substr( literalStart, literalEnd - literalStart );

				break;

				// COMMA
			case ',':
				// ',' Token
				type = Token::TokenType::COMMA;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// DOT
			case '.':
				type = Token::TokenType::DOT;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// COLON
			case ':':
				// '::' Token
				if (reader.peek() == ':')
				{
					reader.advance();

					type = Token::TokenType::DOUBLE_COLON;
					lexeme = RAW_LEXEME;
					literal = std::monostate {};

					break;
				}

				// ':' Token
				type = Token::TokenType::COLON;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// QUESTION MARK
			case '?':
				// '?' Token
				type = Token::TokenType::QUESTION;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// SEMICOLON
			case ';':
				// ';' Token
				type = Token::TokenType::SEMICOLON;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// *------------*-------------*-------------*
				//  GROUPING SYMBOLS
				// *------------*-------------*-------------*

				// LEFT PAREN
			case '(':
				// '(' Token
				type = Token::TokenType::LEFT_PAREN;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// RIGHT PAREN
			case ')':
				// ')' Token
				type = Token::TokenType::RIGHT_PAREN;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// LEFT BRACE
			case '{':
				// '{' Token
				type = Token::TokenType::LEFT_BRACE;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// RIGHT BRACE
			case '}':
				// '}' Token
				type = Token::TokenType::RIGHT_BRACE;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// LEFT BRACKET
			case '[':
				// '[' Token
				type = Token::TokenType::LEFT_BRACKET;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

				// RIGHT BRACKET
			case ']':
				// ']' Token
				type = Token::TokenType::RIGHT_BRACKET;
				lexeme = RAW_LEXEME;
				literal = std::monostate {};

				break;

			default:
				if (reader.isAlpha( c ))
				{
					// Grab the first character 
					std::string identifier( 1, c );

					// Get the identifier/reserved word
					while (!reader.isAtEnd() && reader.isAlphanum())
					{
						identifier += reader.get();
					}

					// Get the string regardless of identifier or reserved word
					lexeme = reader.getSource().substr(
						tokenStart.getIndex(),
						reader.getCurrentIndex() - tokenStart.getIndex()
					);

					// set literal to monostate (nothing)
					literal = std::monostate {};

					// Check string against our reserved words map
					if (const auto it = Token::RESERVED_WORDS.find( identifier );
						it != Token::RESERVED_WORDS.end())
					{
						// If a find, set it as our type and we're done
						// using second value of our keyword map, which is
						// of (std::string, Token::TokenType)
						type = it->second;
						break;
					}

					// If not a find, we're an identifier
					// Set our type to identifier and we're done
					type = Token::TokenType::IDENTIFIER;
					break;
				}

				if (reader.isNumber( c ))
				{
					literalStart = tokenStart.getIndex();
					double d = scanNumber( tokenStart );
					literalEnd = reader.getCurrentIndex();

					// Get the raw lexeme substring -- we will
					// use this to determine what type the number is (dub or int)
					lexeme = reader.getSource().substr( literalStart, literalEnd - literalStart );

					if (lexeme.contains( "." ))
					{
						type = Token::TokenType::FLOAT_LITERAL;
						literal = d;
						break;
					}

					try
					{
						type = Token::TokenType::INTEGER_LITERAL;
						literal = std::stoll( std::string( lexeme ) );
						break;
					}
					catch (const std::out_of_range&)
					{
						const Location errorLocation(
							tokenStart.getLine(),
							tokenStart.getChar(),
							tokenStart.getIndex(),
							lexeme.size()
						);
						throw ScannerException(
							"Number literal out of range",
							reader,
							errorLocation
						);
					}
				}

				// Unexpected character -- throw
				const Location errorLocation(
					tokenStart.getLine(),
					tokenStart.getChar(),
					tokenStart.getIndex(),
					1
				);
				throw ScannerException(
					std::string( "Unexpected character '" ) + c + "' at",
					reader,
					errorLocation
				);
		}

		tokenList.emplace_back(
			type,
			lexeme,
			tokenStart,
			literal
		);

		if (reader.isAtEnd())
		{
			return tokenList;
		}
	}
}

std::vector<Token> Scanner::scan()
{
	if (hasBeenScanned)
	{
		throw ScannerException( "Scanner has already scanned this source.", reader.getSourcePath() );
	}

	// This loop allows the collection of all
	// exceptions contained in the source string
	// before exiting
	while (!reader.isAtEnd())
	{
		try
		{
			std::vector<Token> newList = scanLine();

			// Only add the contents of the list if it isn't empty
			if (!newList.empty())
			{
				tokenList.insert(
					tokenList.end(),
					std::make_move_iterator( newList.begin() ),
					std::make_move_iterator( newList.end() )
				);
			}
		}
		catch (const ScannerException& e)
		{
			exception = true;
			std::cerr << DiagnosticFormatter::errorPrefix( e.getSourcePath() ) << e.what() << "\n";
		}
	}

	// Emit the EOF token
	tokenList.emplace_back(
		Token::TokenType::EOFSYMBOL,
		"\0",
		reader.getLocation()
	);

	hasBeenScanned = true;

	return tokenList;
}
