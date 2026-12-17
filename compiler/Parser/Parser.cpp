// Standard library dependencies
#include <vector>
#include <variant>
#include <memory>
#include <utility>
#include <string>
#include <iostream>
#include <string_view>

// Local dependencies
#include "..\Semantics\Headers\Scope.h"
#include "..\Scanner\Headers\Location.h"
#include "..\Scanner\Headers\Token.h"
#include "..\Exceptions\ParserException.h"
#include "Headers\Parser.h"
#include "Headers\Expr.h"
#include "Headers\Stmt.h"

// Forward declarations
bool isTypeOrModifier( const Token& );
bool isType( const Token& );
bool isModifier( const Token& );

std::vector<StmtPtr> Parser::parse()
{
	// The statement list
	std::vector<StmtPtr> statementList { };

	while (!stream.isAtEnd())
	{
		parseStatementRecovering(statementList, false);
	}

	// Return the statement list
	return statementList;
}

void Parser::reportException(const ParserException& exception)
{
	std::cerr << DiagnosticFormatter::errorPrefix( exception.getSourcePath() ) << exception.what() << "\n";
	setExceptionOccurred();
}

void Parser::parseStatementRecovering(std::vector<StmtPtr>& statements, const bool inBlock)
{
	const std::size_t start = stream.location();

	try
	{
		// Attempt to parse a statement here where it is safe(r)
		statements.push_back(parseStatement());
	}
	catch (const ParserException& exception)
	{
		// Properly catch and report exceptions, and synchronize
		// the parser to continue reporting errors.
		reportException(exception);
		synchronizeStatement(start, inBlock);
	}
}

void Parser::synchronizeStatement(const std::size_t start, const bool inBlock)
{
	std::size_t braces = 0;
	std::size_t parentheses = 0;
	std::size_t brackets = 0;

	const auto& tokens = stream.getTokenList();
	const Token::TokenType first = tokens[start].getType();

	const bool controlStatement = first == Token::TokenType::IF || first == Token::TokenType::WHILE
		|| first == Token::TokenType::FOR || first == Token::TokenType::LEFT_BRACE;

	// Track delimiters belonging to the failed statement
	const auto updateDepth = [&]( const Token::TokenType type)
	{
		if		(type == Token::TokenType::LEFT_BRACE) ++braces;
		else if (type == Token::TokenType::RIGHT_BRACE && braces > 0) --braces;
		else if (type == Token::TokenType::LEFT_PAREN) ++parentheses;
		else if (type == Token::TokenType::RIGHT_PAREN && parentheses > 0) --parentheses;
		else if (type == Token::TokenType::LEFT_BRACKET) ++brackets;
		else if (type == Token::TokenType::RIGHT_BRACKET && brackets > 0) --brackets;
	};

	// Rebuild nesting from the tokens consumed before the error
	for (std::size_t index = start; index < stream.location(); ++index)
	{
		updateDepth(tokens[index].getType());
	}

	// A consumed semicolon already ended the statement
	if (stream.location() > start && braces == 0 && parentheses == 0 && brackets == 0
		&& stream.previous().getType() == Token::TokenType::SEMICOLON)
	{
		return; // 🐢
	}

	while (!stream.isAtEnd())
	{
		const Token::TokenType type = stream.peek().getType();

		// Leave the enclosing block's brace for its parser
		if (type == Token::TokenType::RIGHT_BRACE && braces == 0)
		{
			if (!inBlock) stream.advance();
			return;
		}

		// Ignore semicolons inside nested delimiters
		if (type == Token::TokenType::SEMICOLON && braces == 0 && parentheses == 0 && brackets == 0)
		{
			stream.advance();
			return;
		}

		updateDepth(type);
		stream.advance();

		// A skipped control-flow block ends here unless an else follows
		if (controlStatement && type == Token::TokenType::RIGHT_BRACE && braces == 0
			&& parentheses == 0 && brackets == 0)
		{
			if (first == Token::TokenType::IF && stream.match( Token::TokenType::ELSE))
			{
				continue;
			}

			return;
		}
	}
}

StmtPtr Parser::parseStatement()
{
	// Declaration statement
	if (isTypeOrModifier( stream.peek() ))
	{
		// Return the StmtPtr-wrapped DeclarationStmt
		return parseDeclarationStmt();
	}

	switch (stream.peek().getType())
	{
		// Expression-led statements
		case Token::TokenType::PLUS_PLUS:
		case Token::TokenType::MINUS_MINUS:
		case Token::TokenType::IDENTIFIER:
		case Token::TokenType::STAR:
		{
			return parseExpressionStmt();
		}

		// Block statement
		case Token::TokenType::LEFT_BRACE:
		{
			stream.advance();
			return parseBlockStmt();
		}
		// Return statement
		case Token::TokenType::RETURN:
		{
			stream.advance();
			return parseReturnStmt();
		}
		// If statement
		case Token::TokenType::IF:
		{
			stream.advance();
			return parseIfStmt();
		}
		// While statement
		case Token::TokenType::WHILE:
		{
			stream.advance();
			return parseWhileStmt();
		}
		// For statement
		case Token::TokenType::FOR:
		{
			stream.advance();
			return parseForStmt();
		}

		// Yield statement
		case Token::TokenType::YIELD:
		{
			stream.advance();
			return parseYieldStmt();

		}

		// Unknown/unexpected token
		default:
			throw ParserException(
				"Unknown or unexpected token '" + std::string( stream.peek().getLexeme() ) + "' at",
				getSource(), getSourcePath(),
				stream.peek()
			);
	}
}

StmtPtr Parser::parseExpressionStmt()
{
	const Token stmtStart = stream.peek();

	const bool startsWithIncrement = stmtStart.getType() == Token::TokenType::PLUS_PLUS
		|| stmtStart.getType() == Token::TokenType::MINUS_MINUS;

	ExprPtr expression = parseExpression();

	if (!stream.match( Token::TokenType::SEMICOLON ))
	{
		throw ParserException(
			"Expected semicolon in expression statement, got '" + std::string( stream.peek().getLexeme() ) + "' at",
			getSource(), getSourcePath(),
			stream.peek()
		);
	}

	if (!expression)
	{
		throw ParserException(
			"Expected expression in statement, got nullptr at",
			getSource(), getSourcePath(),
			stmtStart
		);
	}

	if (!startsWithIncrement)
	{
		if (auto* assignment = std::get_if<AssignmentExpr>( &expression->node ))
		{
			return std::make_unique<Stmt>(
				Stmt { .node = AssignmentStmt { .assignment = std::move( *assignment ) } }
			);
		}

		const UnaryExpr* unary = std::get_if<UnaryExpr>( &expression->node );
		const bool isPostfixIncrement = unary != nullptr
			&& unary->fixity == UnaryFixity::POSTFIX
			&& (unary->unaryOp.getType() == Token::TokenType::PLUS_PLUS
				|| unary->unaryOp.getType() == Token::TokenType::MINUS_MINUS);

		if (!isPostfixIncrement && !std::holds_alternative<CallExpr>( expression->node ))
		{
			throw ParserException(
				"Unexpected expression in statement at",
				getSource(), getSourcePath(),
				stmtStart
			);
		}
	}

	return std::make_unique<Stmt>(
		Stmt {
			.node = ExpressionStmt {
				.expression = std::move( expression )
			}
		}
	);
}

/// @brief Parses a block statement by collecting contained statements until a closing brace is found.
/// @return A `StmtPtr` to a block statement containing all parsed statements
/// @throws `ParserException` if the block is unterminated.
/// @author Nicholas J. Griebel
StmtPtr Parser::parseBlockStmt()
{
	// Wrap the BlockStmt in a unique Stmt pointer
	return std::make_unique<Stmt>(
		Stmt {
			.node = parseBlock()
		}
	);
}

BlockStmt Parser::parseBlock()
{
	std::vector<StmtPtr> statementList { };

	// Get the starting brace token for exception diagnostics
	const Token blockStart = stream.previous();

	// Get all statements contained in the block until
	// we reach the terminating brace or the end of the source string
	while (!stream.match( Token::TokenType::RIGHT_BRACE ))
	{
		// Reached end of source string without a terminating brace
		if (stream.isAtEnd())
		{
			throw ParserException(
				"Unterminated block at",
				getSource(), getSourcePath(),
				blockStart
			);
		}

		parseStatementRecovering(statementList, true);
	}

	// Return the block statement
	return BlockStmt {
		.stmtList = std::move( statementList )
	};
}

StmtPtr Parser::parseYieldStmt()
{
	ExprPtr EXPRESSION = parseExpression();

	if (stream.match( Token::TokenType::SEMICOLON ))
	{
		return std::make_unique<Stmt>(
			Stmt {
				.node = YieldStmt {
					.expression = std::move( EXPRESSION )
				}
			}
		);
	}

	// Missing semicolon
	throw ParserException(
		"Missing semicolon in yield statement at",
		getSource(), getSourcePath(),
		stream.peek()
	);
}

StmtPtr Parser::parseIfStmt()
{
	// Get the IF token for exception diagnostics
	const Token& start = stream.previous();

	if (stream.match( Token::TokenType::LEFT_PAREN ))
	{
		// Get the if condition
		ExprPtr condition = parseExpression();
		if (stream.match( Token::TokenType::RIGHT_PAREN ))
		{
			// Get the then body
			StmtPtr thenBody = parseStatement();

			if (stream.match( Token::TokenType::ELSE ))
			{
				// If statement with then body and else body
				return std::make_unique<Stmt>(
					Stmt {
						.node = IfStmt {
							.condition = std::move( condition ),
							.thenBody = std::move( thenBody ),
							.elseBody = parseStatement()
						}
					}
				);
			}

			// If statement with then body and no else body
			return std::make_unique<Stmt>(
				Stmt {
					.node = IfStmt {
						.condition = std::move( condition ),
						.thenBody = std::move( thenBody ),
						.elseBody = nullptr
					}
				}
			);
		}

		// Missing right parenthesis
		throw ParserException(
			"Expected ')', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
			getSource(), getSourcePath(),
			start,
			stream.peek()
		);
	}
	// Missing left parenthesis
	throw ParserException(
		"Expected '(', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
		getSource(), getSourcePath(),
		start,
		stream.peek()
	);
}

StmtPtr Parser::parseWhileStmt()
{
	const Token& start = stream.previous();

	if (stream.match( Token::TokenType::LEFT_PAREN ))
	{
		ExprPtr condition = parseExpression();

		if (stream.match( Token::TokenType::RIGHT_PAREN ))
		{
			return std::make_unique<Stmt>(
				Stmt {
					.node = WhileStmt {
						.condition = std::move( condition ),
						.loopBody = parseStatement()
					}
				}
			);
		}

		// Missing right parenthesis
		throw ParserException(
			"Expected ')', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
			getSource(), getSourcePath(),
			start,
			stream.peek()
		);
	}

	// Missing left parenthesis
	throw ParserException(
		"Expected '(', but got '" + std::string( stream.peek().getLexeme() ) + "' at", // 🐢
		getSource(), getSourcePath(),
		start,
		stream.peek()
	);
}

bool isType( const Token& token )
{
	// Note: We will need a way to check against user defined types
	// (perhaps not in this pass, however. )

	return token.getType() == Token::TokenType::BOOL
		|| token.getType() == Token::TokenType::INT
		|| token.getType() == Token::TokenType::LONG
		|| token.getType() == Token::TokenType::FLOAT
		|| token.getType() == Token::TokenType::DOUBLE
		|| token.getType() == Token::TokenType::CHAR
		|| token.getType() == Token::TokenType::STRING
		|| token.getType() == Token::TokenType::VOID
		|| token.getType() == Token::TokenType::AUTO
		|| token.getType() == Token::TokenType::OBJECT
		|| token.getType() == Token::TokenType::STRUCT
		|| token.getType() == Token::TokenType::ENUM;
}

/// @brief Check whether a given token's TokenType is a modifier<br>
/// @param token (const Token &) The token to check<br>
/// @return bool representing truth of isModifier
bool isModifier( const Token& token )
{
	return token.getType() == Token::TokenType::CONST
		|| token.getType() == Token::TokenType::STATIC
		|| token.getType() == Token::TokenType::DYNAMIC;
}

/// @brief Check whether a given token's TokenType is a type or a modifier<br>
/// @param token (const Token &) The token to check<br>
/// @return bool representing truth of isTypeOrModifier
bool isTypeOrModifier( const Token& token )
{
	// /* When the custom type list is implemented, include me here */
	//
	// #include <algorithm> // (required)
	//
	// // Check if this identifier is a custom type 
	// if (token.getType() == Token::TokenType::IDENTIFIER)
	// {
	//		return std::find(customTypes.begin(), customTypes.end(), token.getLexeme()) != customTypes.end();
	// }
	//

	// NOTE: The below code can be replaced by a data structure
	//			lookup for (potentially) much higher speed and 
	//			less comparisons
	return (
		   token.getType() == Token::TokenType::CONST
		|| token.getType() == Token::TokenType::STATIC
		|| token.getType() == Token::TokenType::DYNAMIC
		|| token.getType() == Token::TokenType::BOOL
		|| token.getType() == Token::TokenType::INT
		|| token.getType() == Token::TokenType::LONG
		|| token.getType() == Token::TokenType::FLOAT
		|| token.getType() == Token::TokenType::DOUBLE
		|| token.getType() == Token::TokenType::CHAR
		|| token.getType() == Token::TokenType::STRING
		|| token.getType() == Token::TokenType::VOID
		|| token.getType() == Token::TokenType::AUTO
		|| token.getType() == Token::TokenType::OBJECT
		|| token.getType() == Token::TokenType::STRUCT
		|| token.getType() == Token::TokenType::ENUM
	);
}

FunctionDeclarationTail Parser::parseFunctionDeclarationTail()
{
	std::vector<Variable> variables;
	
	while (!stream.isAtEnd())
	{
		std::vector<Token> MODIFIERS {};
		
		// Empty parameter list?
		if (stream.match(Token::TokenType::RIGHT_PAREN))
		{
			break;
		}

		// Get our modifiers (if they exist)
		while (isModifier( stream.peek() ))
		{
			MODIFIERS.push_back( stream.get() );
		}

		// Get the type of the parameter
		if (isType(stream.peek()))
		{
			const Token& TYPE = stream.get();

			std::size_t PTRDEPTH = 0;

			// Get our pointer depth (if it exists)
			while (!stream.isAtEnd() && stream.match( Token::TokenType::STAR ))
			{
				++PTRDEPTH;
			}

			Type variableType = {
				.modifiers = MODIFIERS,
				.type = TYPE,
				.ptrDepth = PTRDEPTH
			};

			if (stream.match(Token::TokenType::IDENTIFIER))
			{

				// Set our parameter's name
				std::string_view NAME = stream.previous().getLexeme();
				Location LOCATION = Location( stream.previous().getLocation() );

				ExprPtr DEFAULTVALUE = nullptr;

				// Get the variable's default value (if it exists)
				if (stream.match(Token::TokenType::EQUAL))
				{
					DEFAULTVALUE = parseExpression();
				}
				else
				{
					DEFAULTVALUE = nullptr;
				}

				variables.emplace_back(
					Variable {
						.type = variableType,
						.name = NAME.data(),
						.location = LOCATION,
						.value = std::move(DEFAULTVALUE)
					}
				);

				// End of the parameter list?
				if (stream.match(Token::TokenType::RIGHT_PAREN))
				{
					break;
				}
				
				// Another parameter coming?
				if (!stream.match(Token::TokenType::COMMA))
				{
					// Missing comma in param list
					throw ParserException(
						"Missing separator in parameter list at",
						getSource(), getSourcePath(),
						stream.peek()
					);
				}
			}
			else
			{
				// Invalid token used as identifier
				throw ParserException(
					"Invalid identifier used in function parameter list at",
					getSource(), getSourcePath(),
					stream.peek()
				);
			}
			

		}
		else
		{
			// Invalid type used in param list
			throw ParserException(
				"Invalid type used in function parameter list at",
				getSource(), getSourcePath(),
				stream.peek()
			);
		}
	}

	// We have our parameter list, now we need our block

	// Get conventional brace-enclosed block
	if (stream.match(Token::TokenType::LEFT_BRACE))
	{
		return FunctionDeclarationTail {
			.parameters = std::move( variables ),
			.body = parseBlock()
		};
	}

	// Get the single-line expression block
	if (stream.match(Token::TokenType::ARROW_EQUAL))
	{
		// Get the expression body
		ExprPtr exprBody = parseExpression();

		// Make sure it's terminated with a semicolon
		if (stream.match(Token::TokenType::SEMICOLON))
		{
			return FunctionDeclarationTail {
				.parameters = std::move( variables ),
				.body = std::move( exprBody )
			};
		}

		// Missing semicolon after expression body
		throw ParserException(
			"Missing semicolon after function expression body at",
			getSource(), getSourcePath(),
			stream.peek()
		);
	}
	
	// Malformed function body in declaration statement
	throw ParserException(
		"Malformed function body in declaration statement at",
		getSource(), getSourcePath(),
		stream.peek()
	);
}

VariableDeclarationTail Parser::parseVariableDeclarationTail()
{
	if (!stream.check(Token::TokenType::SEMICOLON))
	{	
			return VariableDeclarationTail {
				.initializer = std::move( parseExpression() )
			};
	}

	// Missing initializer value in declaration statement
	// that specifies it has an initializer (int x = __), 
	// where __ is missing.
	throw ParserException(
		"Missing initializer literal in variable declaration statement at",
		getSource(), getSourcePath(),
		stream.peek()
	);
}

StmtPtr Parser::parseDeclarationStmt()
{
	const Token &start = stream.peek();
	DeclarationStmt stmt = parseDeclaration();

	// If we're a variable declaration statement, consume the
	// trailing semicolon (since it wasnt used for a For statement)
	if (std::holds_alternative<VariableDeclarationTail>(stmt.tail))
	{
		if (stream.match( Token::TokenType::SEMICOLON ))
		{
			return std::make_unique<Stmt>(
				Stmt {
					.node = std::move( stmt )
				}
			);
		}

		throw ParserException(
			"Expected semicolon in variable declaration statement, got '"
				+ std::string(stream.peek().getLexeme()) + "' instead at",
			getSource(), getSourcePath(),
			stream.peek()
		);
	}
	
	if (std::holds_alternative<FunctionDeclarationTail>(stmt.tail))
	{
		return std::make_unique<Stmt>(
			Stmt {
				.node = std::move( stmt )
			}
		);
	}
	
	throw ParserException(
		"Unexpected syntax used in declaration statement at",
		getSource(), getSourcePath(),
		start,
		stream.peek()
	);
}

DeclarationStmt Parser::parseDeclaration()
{
	std::vector<Token> MODIFIERS { };

	// Get modifiers
	while (isModifier( stream.peek() ))
	{
		// Push the modifier to the vector
		MODIFIERS.push_back( stream.get() );
	}

	// Make sure we're at a type
	if (isType( stream.peek() ))
	{
		Token TYPE = stream.get();

		// Check and get ptr depth
		std::size_t PTRDEPTH = 0;

		while (!stream.isAtEnd() && stream.match(Token::TokenType::STAR))
		{
			++PTRDEPTH;
		}

		// Get the name of the declaration
		if (stream.match(Token::TokenType::IDENTIFIER))
		{
			Token NAME = stream.previous();

			// Function declaration?
			if (stream.match(Token::TokenType::LEFT_PAREN))
			{
				// Return a DeclarationStmt as a function declaration
				return DeclarationStmt {
					.modifiers = MODIFIERS,
					.type = TYPE,
					.ptrDepth = PTRDEPTH,
					.name = NAME,
					.tail = parseFunctionDeclarationTail() // Get the tail inline (avoids using a temporary)
				};
			}

			// Variable declaration?
			if (stream.match(Token::TokenType::EQUAL))
			{
				// Return a DeclarationStmt as a variable declaration
				// NOTE: Trailing semicolon is not consumed here to maintain 
				//			compatibility with the way that parseForStmt works.
				return DeclarationStmt {
					.modifiers = MODIFIERS,
					.type = TYPE,
					.ptrDepth = PTRDEPTH,
					.name = NAME,
					.tail = parseVariableDeclarationTail() // Get the tail inline (avoids using a temporary)
				};
			}

			// Variable declaration with no initializer?
			if (stream.check(Token::TokenType::SEMICOLON))
			{
				// Return a declaration statement with a null VariableDeclarationTail initializer
				return DeclarationStmt {
					.modifiers = MODIFIERS,
					.type = TYPE,
					.ptrDepth = PTRDEPTH,
					.name = NAME,
					.tail = VariableDeclarationTail { .initializer = nullptr }
				};
			}

			// Unexpected token
			throw ParserException(
				"Unexpected token '" + std::string(stream.peek().getLexeme()) + "' in declaration statement at",
				getSource(), getSourcePath(),
				stream.peek()
			);
		}

		// We didn't get an identifier
		throw ParserException(
			"Expected an identifier in declaration statement, got '" + std::string( stream.peek().getLexeme() ) + "' at",
			getSource(), getSourcePath(),
			stream.peek()
		);
	}

	// We didn't get an expected type
	throw ParserException(
		"Unexpected/invalid type '" + std::string( stream.peek().getLexeme() ) + "' in declaration statement at",
		getSource(), getSourcePath(),
		stream.peek()
	);
}

StmtPtr Parser::parseForStmt()
{
	const Token& start = stream.previous();

	if (stream.match( Token::TokenType::LEFT_PAREN ))
	{
		ForInitializer initializer;

		// get the initializer stmt(or expr, or empty)
		if (stream.check( Token::TokenType::SEMICOLON ))
		{
			// empty initializer (e.g for (; ...)
			initializer = std::monostate { };
		}
		else if (isTypeOrModifier( stream.peek() ))
		{
			DeclarationStmt declarationStmt = parseDeclaration();

			// Check if the declaration is a variable declaration
			if (std::holds_alternative<VariableDeclarationTail>( declarationStmt.tail ))
			{
				// Check if we actually have a variable declaration initializer
				if (const auto * variableTail =
					std::get_if<VariableDeclarationTail>(&declarationStmt.tail);
					variableTail && !variableTail->initializer)
				{
					// No variable declaration initializer -- throw exception
					throw ParserException(
						"Missing variable declaration initializer in for header at",
						getSource(), getSourcePath(),
						start,
						stream.peek()
					);
				}

				// Set the initializer to the variable declaration statement
				initializer = std::move( declarationStmt );
			}
			else
			{
				// Function declarations not valid as initializers
				throw ParserException(
					"Function declarations are not valid initializers in for statements",
					getSource(), getSourcePath(),
					start,
					stream.peek()
				);
			}
		}
		else
		{
			// expression initializer (e.g x = 3)
			initializer = parseExpression();
		}

		if (stream.match( Token::TokenType::SEMICOLON ))
		{
			// Check if the condition is empty or not
			ExprPtr condition;
			if (stream.check( Token::TokenType::SEMICOLON ))
			{
				condition = nullptr;
			}
			else
			{
				condition = parseExpression();
			}

			// Make sure the second semicolon exists
			if (stream.match( Token::TokenType::SEMICOLON ))
			{
				// Empty action
				if (stream.match( Token::TokenType::RIGHT_PAREN ))
				{
					// Add the for statement to the tree
					return std::make_unique<Stmt>(
						Stmt {
							.node = ForStmt {
								.initializer = std::move( initializer ),
								.condition = std::move( condition ),
								.action = nullptr,
								.loopBody = parseStatement()
							}
						}
					);
				}

				// !Empty action
				ExprPtr action = parseExpression();
				if (stream.match( Token::TokenType::RIGHT_PAREN ))
				{
					return std::make_unique<Stmt>(
						Stmt {
							.node = ForStmt {
								.initializer = std::move( initializer ),
								.condition = std::move( condition ),
								.action = std::move( action ),
								.loopBody = parseStatement()
							}
						}
					);


				}

				// Missing closing parenthesis
				throw ParserException(
					"Expected ')', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
					getSource(), getSourcePath(),
					stream.peek()
				);
			}

			// Missing second semicolon
			throw ParserException(
				"Missing second semicolon in for header at",
				getSource(), getSourcePath(),
				stream.peek()
			);
		}

		throw ParserException(
			"Missing first semicolon in for header at",
			getSource(), getSourcePath(),
			stream.peek()
		);
	}

	// Missing opening parenthesis
	throw ParserException(
		"Expected '(', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
		getSource(), getSourcePath(),
		start,
		stream.peek()
	);
}

StmtPtr Parser::parseReturnStmt()
{
	const Token& start = stream.previous();

	// Empty return
	if (stream.match( Token::TokenType::SEMICOLON ))
	{
		return std::make_unique<Stmt>(
			Stmt {
				.node = ReturnStmt {
					.expression = nullptr
				}
			}
		);
	}

	ExprPtr expression = parseExpression();

	if (!stream.match( Token::TokenType::SEMICOLON ))
	{
		throw ParserException(
			stream.isAtEnd()
				? "Missing ';' in return statement at " + std::string( start.getLexeme() )
				: "Expected ';', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
			getSource(), getSourcePath(),
			stream.isAtEnd()
				? start
				: stream.peek()
		);
	}

	// Return with expression
	return std::make_unique<Stmt>(
		Stmt {
			.node = ReturnStmt {
				.expression = std::move( expression )
			}
		}
	);
}

