#include <variant>
#include <memory>
#include <utility>
#include <string>
#include <vector>

#include "Headers\Parser.h"
#include "Headers\TokenStream.h"
#include "..\Scanner\Headers\Token.h"
#include "..\Exceptions\ParserException.h"
#include "Headers\Expr.h"

// Primary entry point (used by the statement parser)
ExprPtr Parser::parseExpression()
{
	return assignment();
}

ExprPtr Parser::assignment()
{
	// Get our LHS expression
	Token expressionStart = stream.peek();
	ExprPtr lhs = logicalOr();
	Token expressionEnd = stream.peek();

	// Verify that we have an assignment operator
	if (stream.match( Token::TokenType::EQUAL, Token::TokenType::PLUS_EQUAL,
					  Token::TokenType::MINUS_EQUAL, Token::TokenType::STAR_EQUAL,
					  Token::TokenType::SLASH_EQUAL, Token::TokenType::PERCENT_EQUAL,
					  Token::TokenType::AMPERSAND_EQUAL, Token::TokenType::BAR_EQUAL,
					  Token::TokenType::CARET_EQUAL, Token::TokenType::LESS_LESS_EQUAL,
					  Token::TokenType::GREATER_GREATER_EQUAL))
	{
		// Get our assignment operator
		Token assignOp = stream.previous();
		
		const bool isVariable = std::holds_alternative<VariableExpr>(lhs->node);
		const UnaryExpr* unary = std::get_if<UnaryExpr>(&lhs->node);
		const bool isDereference = unary != nullptr
			&& unary->fixity == UnaryFixity::PREFIX
			&& unary->unaryOp.getType() == Token::TokenType::STAR;

		if (isVariable || isDereference)
		{
			// Add the assignment onto the tree
			return std::make_unique<Expr>(
				Expr {
					.node = AssignmentExpr{
						.target = std::move( lhs ),
						.assignOp = assignOp,
						.expression = assignment()
					}
				}
			);
		}

		throw ParserException(
			"Invalid identifier found at",
			getSource(), getSourcePath(),
			expressionStart,
			expressionEnd
		);
	}

	return lhs;
}

ExprPtr Parser::logicalOr()
{
	auto lhs = logicalAnd();

	while (stream.match(Token::TokenType::OR))
	{
		lhs = std::make_unique<Expr>(
			Expr {
				.node = LogicalExpr {
					.lhs = std::move( lhs ),
					.logicalOp = stream.previous(),
					.rhs = logicalAnd()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::logicalAnd()
{
	auto lhs = bitwiseOr();

	while (stream.match(Token::TokenType::AND))
	{
		lhs = std::make_unique<Expr>(
			Expr {
				.node = LogicalExpr {
					.lhs = std::move( lhs ),
					.logicalOp = stream.previous(),
					.rhs = bitwiseOr()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::bitwiseOr()
{
	auto lhs = bitwiseXor();

	while (stream.match(Token::TokenType::BAR))
	{
		lhs = std::make_unique<Expr>(
			Expr {
				.node = BitwiseExpr {
					.lhs = std::move( lhs ),
					.bitwiseOp = stream.previous(),
					.rhs = bitwiseXor()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::bitwiseXor()
{
	auto lhs = bitwiseAnd();

	while (stream.match(Token::TokenType::CARET))
	{
		lhs = std::make_unique<Expr>(
			Expr {
				.node = BitwiseExpr {
					.lhs = std::move(lhs),
					.bitwiseOp = stream.previous(),
					.rhs = bitwiseAnd()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::bitwiseAnd()
{
	auto lhs = equality();

	while (stream.match(Token::TokenType::AMPERSAND))
	{
		lhs = std::make_unique<Expr>(
			Expr {
				.node = BitwiseExpr {
					.lhs = std::move( lhs ),
					.bitwiseOp = stream.previous(),
					.rhs = equality()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::equality()
{
	auto lhs = relational();

	if (stream.match(Token::TokenType::EQUAL_EQUAL, Token::TokenType::NOT_EQUAL))
	{
		// We're gonna want a copy of this token due to
		// the expression trees outliving the lifetime of 
		// the tokenList contained here
		const Token equalityOp = stream.previous();

		ExprPtr rhs = relational();

		// Make sure there isn't an attempt at chaining
		// equality expressions (not valid)
		if (stream.check(Token::TokenType::EQUAL_EQUAL)
			|| stream.check(Token::TokenType::NOT_EQUAL))
		{
			throw ParserException(
				"Unexpected operator '" + std::string( stream.peek().getLexeme() ) + "' at",
				getSource(), getSourcePath(),
				stream.peek()
			);
		}

		// Add the equality node to the tree
		return std::make_unique<Expr>(
			Expr {
					.node = EqualityExpr{
						.lhs = std::move( lhs ),
						.equalityOp = equalityOp,
						.expression = std::move(rhs)
					}
			    }
		);
	}

	return lhs;
}

ExprPtr Parser::relational()
{
	auto lhs = bitShift();

	if (stream.match(Token::TokenType::LESS, Token::TokenType::LESS_EQUAL,
		Token::TokenType::GREATER, Token::TokenType::GREATER_EQUAL))
	{
		const Token comparisonOp = stream.previous();

		auto rhs = bitShift();

		// Make sure there isn't an attempt at chaining
		// relational expressions (not valid)
		if (stream.check(Token::TokenType::LESS)
			|| stream.check(Token::TokenType::LESS_EQUAL)
			|| stream.check(Token::TokenType::GREATER)
			|| stream.check(Token::TokenType::GREATER_EQUAL))
		{
			throw ParserException(
				"Unexpected operator '" + std::string( stream.peek().getLexeme() ) + "' at",
				getSource(), getSourcePath(),
				stream.peek()
			);
		}

		// Add the comparison node to the tree
		lhs = std::make_unique<Expr>(
			Expr { 
				.node = ComparisonExpr {
					.lhs = std::move( lhs ),
					.comparisonOp = comparisonOp,
					.expression = std::move( rhs )
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::bitShift()
{
	auto lhs = addition();

	while (stream.match(Token::TokenType::LESS_LESS, Token::TokenType::GREATER_GREATER))
	{
		lhs = std::make_unique<Expr>(
			Expr {
				.node = BitwiseExpr {
					.lhs = std::move( lhs ),
					.bitwiseOp = stream.previous(),
					.rhs = addition()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::addition()
{
	// Addition / Subtraction
	auto lhs = factor();

	while (stream.match(
		Token::TokenType::PLUS,
		Token::TokenType::MINUS))
	{

		lhs = std::make_unique<Expr>(
			Expr {
				.node = BinaryExpr{
					.left = std::move( lhs ),
					.op = stream.previous(),
					.right = factor()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::factor()
{
	auto lhs = unary();

	// Make sure we're the correct operator
	while (stream.match(
		Token::TokenType::STAR,
		Token::TokenType::SLASH,
		Token::TokenType::PERCENT))
	{
		// Get our operator
		const Token op = stream.previous();

		auto rhs = unary();

		// Set our LHS as the unique pointer
		lhs = std::make_unique<Expr>(
			Expr { 
				.node = BinaryExpr{
					.left = std::move( lhs ), 
					.op = op, 
					.right = std::move( rhs )
				} 
			}
		);
	}

	return lhs;
}

ExprPtr Parser::unary()
{
	// Prefix?
	if (stream.match(Token::TokenType::PLUS, Token::TokenType::MINUS, 
		Token::TokenType::STAR, Token::TokenType::AMPERSAND,
		Token::TokenType::PLUS_PLUS, Token::TokenType::MINUS_MINUS,
		Token::TokenType::NOT))
	{
		return std::make_unique<Expr>(
			Expr {
				.node = UnaryExpr {
					.unaryOp = stream.previous(),
					.operand = unary(),
					.fixity = UnaryFixity::PREFIX
				}
			}
		);
	}

	// Postfix?
	auto operand = call();
	if (stream.match(Token::TokenType::PLUS_PLUS, Token::TokenType::MINUS_MINUS))
	{
		return std::make_unique<Expr>(
			Expr {
				.node = UnaryExpr {
					.unaryOp = stream.previous(),
					.operand = std::move( operand ),
					.fixity = UnaryFixity::POSTFIX
				}
			}
		);
	}
	
	// Neither
	return operand;
}

// Switch Expression related methods
CaseArm Parser::parseCase()
{
	if (stream.match(Token::TokenType::DEFAULT))
	{
		if (stream.match(Token::TokenType::ARROW_EQUAL))
		{
			// Block body
			if (stream.match(Token::TokenType::LEFT_BRACE))
			{
				const Token& start = stream.previous();
				std::vector<StmtPtr> blockBody { };

				while (!stream.isAtEnd())
				{
					// End of block?
					if (stream.match(Token::TokenType::RIGHT_BRACE))
					{
						return CaseArm {
							.label = nullptr,
							.body = CaseBlock {
								.statements = std::move(blockBody),
								.startLocation = start.getLocation()
							},

							.isDefault = true
						};
					}

					// Otherwise, parse current statement
					parseStatementRecovering( blockBody, true );
				}

				// Missing right brace
				throw ParserException(
					"Missing closing brace in case block starting at",
					getSource(), getSourcePath(),
					start
				);
			}

			// Expression body
			ExprPtr BODY = parseExpression();

			if (stream.match(Token::TokenType::SEMICOLON))
			{
				// Return default case arm
				return CaseArm {
					.label = nullptr,
					.body = std::move( BODY ),
					.isDefault = true
				};
			}
		}
	}

	if (stream.match(Token::TokenType::CASE))
	{
		// Get the case label
		ExprPtr LABEL = parseExpression();

		// Verify correct syntax (=> exists)
		if (stream.match(Token::TokenType::ARROW_EQUAL))
		{
			// Fallthrough operator '^^'
			if (stream.match(Token::TokenType::CARET_CARET))
			{
				// TODO: Figure out how we're going to implement the fallthrough operator
				//			It seems like it may be a little more complex than expected
			}

			// Case block
			else if (stream.match(Token::TokenType::LEFT_BRACE))
			{
				// Get our starting brace for exception diagnostics
				const Token &start = stream.previous();

				std::vector<StmtPtr> STATEMENTS {};

				while (!stream.isAtEnd())
				{
					if (stream.match( Token::TokenType::RIGHT_BRACE ))
					{
						return CaseArm {
							.label = std::move( LABEL ),
							.body = CaseBlock {
									.statements = std::move( STATEMENTS ),
								.startLocation = start.getLocation()
							},

							.isDefault = false
						};
					}

					parseStatementRecovering(STATEMENTS, true);
				}

				throw ParserException(
					"Missing closing brace in case block starting at",
					getSource(), getSourcePath(),
					start
				);
			}

			// Single expression case
			else
			{
				// Parse the body expression
				ExprPtr BODY = parseExpression();

				// Require a terminating semicolon
				if (stream.match(Token::TokenType::SEMICOLON))
				{
					return CaseArm {
						.label = std::move( LABEL ),
						.body = std::move( BODY ),
						.isDefault = false
					};
				}

				// Missing required semicolon
				throw ParserException(
					"Expected ';' after case body, got '" + std::string( stream.peek().getLexeme() ) + "' at",
					getSource(), getSourcePath(),
					stream.peek()
				);
			}
		}

		// Missing equal arrow
		throw ParserException(
			"Expected '=>', but got '" + std::string(stream.peek().getLexeme()) + "' at",
			getSource(), getSourcePath(),
			stream.peek()
		);
	}

	// Unknown/unexpected token
	throw ParserException(
		"Unexpected token '" + std::string( stream.peek().getLexeme() ) + "' at",
		getSource(), getSourcePath(),
		stream.peek()
	);
}

// End switch expression related methods

ExprPtr Parser::call()
{
	// Get the potential identifier (function name)
	ExprPtr CALLEE = term();

	// Get the location of our identifier for exception diagnostics
	const Token& start = stream.previous();

	// Make sure we're actually a call expression
	if (stream.match(Token::TokenType::LEFT_PAREN))
	{
		std::vector<ExprPtr> ARGUMENTS { };

		if (!stream.check( Token::TokenType::RIGHT_PAREN ))
		{
			do
			{
				ARGUMENTS.push_back( parseExpression() );
			}
			while (stream.match( Token::TokenType::COMMA ));
		}

		if (!stream.match( Token::TokenType::RIGHT_PAREN ))
		{
			throw ParserException(
				"Expected ')' after function arguments at",
				getSource(), getSourcePath(),
				stream.peek()
			);
		}

		// We reached right_paren -- put the call expr on the tree
		return std::make_unique<Expr>(
			Expr {
				.node = CallExpr {
					.callee = std::move(CALLEE),
					.arguments = std::move(ARGUMENTS),
					.location = start.getLocation()
				}
			}
		);
	}

	return CALLEE;
}

ExprPtr Parser::term()
{
	// VARIABLE
	if (stream.match(Token::TokenType::IDENTIFIER))
	{
		const Token& name = stream.previous();

		// Add our variable name to the tree
		return std::make_unique<Expr>(
			Expr {
				.node = VariableExpr{
					.name = name
				}
			}
		);
	}

	// LITERAL
	if (
		stream.match(
			Token::TokenType::INTEGER_LITERAL, 
			Token::TokenType::FLOAT_LITERAL,
			Token::TokenType::CHAR_LITERAL,
			Token::TokenType::STRING_LITERAL,
			Token::TokenType::TRUE,
			Token::TokenType::FALSE
	)) {
		// Get the token that contains the literal
		const Token& token = stream.previous();

		if (token.getType() == Token::TokenType::TRUE
			|| token.getType() == Token::TokenType::FALSE)
		{
			// Add a binary literal to the tree
			return std::make_unique<Expr>(
				Expr { 
					.node = LiteralExpr{
						.value = token.getType() == Token::TokenType::TRUE,
						.literalToken = token
					} 
				}
			);
		}

		// Add our literal to the tree
		return std::make_unique<Expr>(
			Expr {
				.node = LiteralExpr{
					.value = token.getLiteral(),
					.literalToken = token
				}
			}
		);
	}

	// GROUPING
	if (stream.match(Token::TokenType::LEFT_PAREN))
	{
		// Get our starting token for exception diagnostics
		const Token& openParen = stream.previous();

		// Get inner expressions
		ExprPtr expression = assignment();

		// Throw on no terminating parenthesis
		if (!stream.match(Token::TokenType::RIGHT_PAREN))
		{
			throw ParserException(
					"Unterminated expression grouping starting at",
					getSource(), getSourcePath(),
					openParen,
					stream.peek()
			);
		}

		// Add our grouping to the tree
		return std::make_unique<Expr>(
			Expr {
				.node = GroupingExpr{
					.grouping = std::move(expression)
				}
			}
		);
	}

	// SWITCH EXPR
	if (stream.match(Token::TokenType::SWITCH))
	{
		// Get start token for certain exception messages
		const Token& start = stream.previous();

		if (stream.match(Token::TokenType::LEFT_PAREN))
		{
			// Get the selector expression
			ExprPtr selector = parseExpression();

			if (stream.match(Token::TokenType::RIGHT_PAREN))
			{
				if (stream.match(Token::TokenType::LEFT_BRACE))
				{
					std::vector<CaseArm> caseArms;
					int totalDefaults = 0;

					// Get all case arms
					while (!stream.isAtEnd() && !stream.match(Token::TokenType::RIGHT_BRACE))
					{
						CaseArm arm = parseCase();

						// Look for the default arm
						if (arm.isDefault)
						{
							++totalDefaults;
						}

						caseArms.push_back( std::move(arm) );
					}

					// Throw an exception if the switch expression has
					// no default arm
					if (totalDefaults < 1)
					{
						throw ParserException(
							"Switch expression requires a default arm",
							getSource(), getSourcePath(),
							start
						);
					}

					// Throw an exception if the switch expression has
					// multiple default arms
					if (totalDefaults > 1)
					{
						throw ParserException(
							"Switch expressions cannot contain more than one default arm",
							getSource(), getSourcePath(),
							start
						);
					}

					return std::make_unique<Expr>(
						Expr {
							.node = SwitchExpr {
								.selector = std::move( selector ),
								.arms = std::move( caseArms )
							}
						}
					);
				}
			}

			throw ParserException(
				"Expected ')', got '" + std::string(stream.peek().getLexeme()) + "' at",
				getSource(), getSourcePath(),
				stream.peek()
			);
		}

		throw ParserException(
			"Malformed switch selector at",
			getSource(), getSourcePath(),
			stream.peek()
		);
	}

	// Unexpected token, throw
	throw ParserException(
		"Expected Variable, Literal or '(', but got '"
		  + std::string( stream.peek().getLexeme() )
		  + "'",
		getSource(), getSourcePath(),
		stream.peek()
	);
}
