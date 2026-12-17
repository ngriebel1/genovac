#include <string>
#include <algorithm>
#include <array>

#include "Headers/SemanticAnalyzer.h"

// TODO: Include these numbers in a header (or potentially 
//			wait to include them in a standard library header)
constexpr long long intMin = -2'147'483'648LL;
constexpr long long intMax = 2'147'483'647LL;
constexpr long long longMin = -9'223'372'036'854'775'807LL - 1;
constexpr long long longMax = 9'223'372'036'854'775'807LL;

constexpr std::array numericTypes {
	Token::TokenType::INT,
	Token::TokenType::LONG,
	Token::TokenType::FLOAT,
	Token::TokenType::DOUBLE
};

// Numeric type check
const auto isNumericType = [] ( const Type& type )
{
		return std::ranges::any_of( numericTypes, [&type] ( Token::TokenType candidate )
		{
				return type.type.getType() == candidate;
		});
};

// Floating type check
const auto isFloating = [] ( const Type& type )
	{
		const auto kind = type.type.getType();
		return kind == Token::TokenType::FLOAT
			|| kind == Token::TokenType::DOUBLE;
	};

Type SemanticAnalyzer::typeOfLiteral( const LiteralExpr& literal, const Scope& scope ) const
{
	// Boolean type
	if (const auto* boolean = std::get_if<bool>( &literal.value ))
	{
		return Type {
			.modifiers = { },
			.type = Token(
				Token::TokenType::BOOL,
				"bool",
				literal.literalToken.getLocation()
			),

			.ptrDepth = 0
		};
	}

	// Char type
	if (const auto* character = std::get_if<char>( &literal.value ))
	{
		return Type {
			.modifiers = { },
			.type = Token(
				Token::TokenType::CHAR,
				"char",
				literal.literalToken.getLocation()
			),

			.ptrDepth = 0
		};
	}

	// String type
	if (const auto* str = std::get_if<std::string>( &literal.value ))
	{
		return Type {
			.modifiers = { },
			.type = Token(
				Token::TokenType::STRING,
				"string",
				literal.literalToken.getLocation()
			),

			.ptrDepth = 0
		};
	}

	// Non-floating point number (method is a classifier)
	// TODO: We currently only support int and long
	//			Add new types to the compiler, those being
	//			int8, int16, int32, short, 
	if (const auto* number = std::get_if<long long>( &literal.value ))
	{
		// Can we be an integer?
		if (*number >= intMin && *number <= intMax)
		{
			return Type {
				.modifiers = { },
				.type = Token(
					Token::TokenType::INT,
					"int",
					literal.literalToken.getLocation()
				),

				.ptrDepth = 0
			};
		}

		// This check is here for portability. Other systems may
		// have longs that are greater in size than the longs on 
		// my system. This check should allow/reject them.
		if (*number >= longMin && *number <= longMax)
		{
			return Type {
				.modifiers = { },
				.type = Token(
					Token::TokenType::LONG,
					"long",
					literal.literalToken.getLocation()
				),

				.ptrDepth = 0
			};
		}

		throw SemanticException(
			"Integer literal is outside the range of supported integer types",
			getSource(), getSourcePath(),
			literal.literalToken.getLocation()
		);
	}

	// floating-point number (method is a classifier)
	// NOTE: All floating point numbers are stored as doubles for now.
	//	We will need to decide what to do about explicit float declarations in the future.
	if (const auto* floatingpoint = std::get_if<double>( &literal.value ))
	{
		return Type {
			.modifiers = { },
			.type = Token(
				Token::TokenType::DOUBLE,
				"double",
				literal.literalToken.getLocation()
			),

			.ptrDepth = 0
		};
	}

	// Somehow an unknown literal made it through
	throw SemanticException(
		"Unknown/invalid literal found at",
		getSource(), getSourcePath(),
		literal.literalToken.getLocation()
	);
}

const Type& SemanticAnalyzer::typeOfVariable( const VariableExpr& variable, const Scope& scope ) const
{
	const Variable* declaration = scope.variableLookup( std::string( variable.name.getLexeme() ) );
	if (!declaration)
	{
		throw SemanticException(
			"Variable '" + std::string( variable.name.getLexeme() ) + "' does not exist",
			getSource(), getSourcePath(),
			variable.name.getLocation()
		);
	}

	return declaration->type;
}

Type SemanticAnalyzer::typeOfExpression( const Expr& expression, const Scope& scope )
{
	// Literal
	if (const auto* literal = std::get_if<LiteralExpr>( &expression.node ))
	{
		return typeOfLiteral( *literal, scope );
	}

	// Variable
	if (const auto* variable = std::get_if<VariableExpr>( &expression.node ))
	{
		return typeOfVariable( *variable, scope );
	}

	// Unary
	if (const auto* unary = std::get_if<UnaryExpr>(&expression.node))
	{
		// TODO -- Implement unary typecheck
	}

	// Binary
	if (const auto* binary = std::get_if<BinaryExpr>( &expression.node ))
	{
		const Type lhsType = typeOfExpression( *binary->left, scope );
		const Type rhsType = typeOfExpression( *binary->right, scope );

		if (isNumericType(lhsType) && isNumericType( rhsType ))
		{
			Token::TokenType resultType = Token::TokenType::INT;
			const char* typeName = "int";

			if (isFloating( lhsType ) || isFloating( rhsType ))
			{
				resultType = Token::TokenType::DOUBLE;
				typeName = "double";
			}
			else if (lhsType.type.getType() == Token::TokenType::LONG
				  || rhsType.type.getType() == Token::TokenType::LONG)
			{
				resultType = Token::TokenType::LONG;
				typeName = "long";
			}

			return Type {
				.modifiers = { },
				.type = Token( resultType, typeName, binary->op.getLocation() ),
				.ptrDepth = 0
			};
		}
	}

	// 
}
