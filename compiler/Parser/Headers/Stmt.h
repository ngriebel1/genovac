#ifndef STMT_H_
#define STMT_H_

#include <variant>
#include <vector>

#include "Expr.h"
#include "..\..\Scanner\Headers\Token.h"
#include "..\..\Semantics\Headers\Scope.h"

struct ExpressionStmt
{
	ExprPtr expression;
};

struct IfStmt
{
	ExprPtr condition;
	StmtPtr thenBody;
	StmtPtr elseBody;
};

struct WhileStmt
{
	ExprPtr condition;
	StmtPtr loopBody;
};

struct ReturnStmt
{
	// Return expression
	ExprPtr expression;
};

struct BlockStmt
{
	std::vector<StmtPtr> stmtList;
};

struct AssignmentStmt
{
	AssignmentExpr assignment;
};

struct VariableDeclarationTail
{
	ExprPtr initializer;
};

struct FunctionDeclarationTail
{
	using functionBody = std::variant<BlockStmt, ExprPtr>;

	std::vector<Variable> parameters;
	functionBody body;
};

// DeclarationStmt can contain either a variable 
// declaration or a function declaration
struct DeclarationStmt
{
	using DeclarationTail = std::variant<VariableDeclarationTail, FunctionDeclarationTail>;

	std::vector<Token> modifiers;
	Token type;
	std::size_t ptrDepth;
	Token name;
	DeclarationTail tail;
};

// Variant used to determine initializer type of for statement
// (No initializer, Expression initializer, or Statement initializer)
using ForInitializer = std::variant<
	std::monostate,			// for (; ...)
	ExprPtr,				// for (x = 3; ...)
	DeclarationStmt			// for (int x = 3; ...)
>;

struct ForStmt
{
	// Condition
	ForInitializer initializer;
	ExprPtr condition;
	ExprPtr action;

	// Body
	StmtPtr loopBody;
};

// Switch expression yield statement
struct YieldStmt
{
	ExprPtr expression;
};

struct Stmt
{
	std::variant<
		ExpressionStmt,
		YieldStmt,
		IfStmt,
		WhileStmt,
		ForStmt,
		ReturnStmt,
		BlockStmt,
		AssignmentStmt,
		VariableDeclarationTail,
		FunctionDeclarationTail,
		DeclarationStmt
	> node;
};

#endif
