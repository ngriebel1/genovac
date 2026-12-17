#ifndef EXPR_H_
#define EXPR_H_

#include <cstdint>
#include <memory>
#include <variant>
#include <vector>

#include "..\..\Scanner\Headers\Token.h"
#include "..\..\Scanner\Headers\Location.h"

struct Expr;
struct Stmt;

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;

struct LiteralExpr
{
	using LiteralValue = Token::LiteralValue;
	LiteralValue value;
	Token literalToken;
};

struct VariableExpr
{
	Token name;
};

struct AssignmentExpr
{
	ExprPtr target; 
	Token assignOp;
	ExprPtr expression;
};

struct CallExpr
{
	ExprPtr callee;
	std::vector<ExprPtr> arguments;
	Location location;
};

struct LogicalExpr
{
	ExprPtr lhs;
	Token logicalOp;
	ExprPtr rhs;
};

struct EqualityExpr
{
	ExprPtr lhs;
	Token equalityOp;
	ExprPtr expression;
};

struct BitwiseExpr
{
	ExprPtr lhs;
	Token bitwiseOp;
	ExprPtr rhs;
};

struct ComparisonExpr
{
	ExprPtr lhs;
	Token comparisonOp;
	ExprPtr expression;
};

struct GroupingExpr
{
	ExprPtr grouping;
};
 
enum class UnaryFixity : std::uint8_t {
	PREFIX, POSTFIX
};

struct UnaryExpr
{
	Token unaryOp;
	ExprPtr operand;
	UnaryFixity fixity;
};

struct BinaryExpr
{
	ExprPtr left;
	Token op;
	ExprPtr right;
};

// *********************************************
//	Switch Expression Structures
// *********************************************

// For multi-statement cases enclosed in braces
struct CaseBlock
{
	std::vector<StmtPtr> statements;
	Location startLocation;
};

// The case arm itself
struct CaseArm
{
	using BodyVariant = std::variant<ExprPtr, CaseBlock>;

	ExprPtr label;
	BodyVariant body;
	bool isDefault;
};

// The default arm (simply no label)
struct DefaultArm
{
	using BodyVariant = std::variant<ExprPtr, CaseBlock>;

	BodyVariant body;
};

// The switch expression itself
struct SwitchExpr
{
	ExprPtr selector;
	std::vector<CaseArm> arms;
};

// The yield statement is defined in Stmt.h

// *********************************************
//	End Switch Expression Structures
// *********************************************

struct Expr
{
	// Valid Expr Types
	std::variant<
		AssignmentExpr,
		LogicalExpr,
		EqualityExpr,
		ComparisonExpr,
		BitwiseExpr,
		LiteralExpr,
		VariableExpr,
		GroupingExpr,
		CallExpr,
		UnaryExpr,
		BinaryExpr,
		SwitchExpr
	> node;
};

#endif
