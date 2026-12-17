#ifndef PARSER_H_
#define PARSER_H_

#include <vector>
#include <string>
#include <string_view>

#include "..\..\Scanner\Headers\Token.h"
#include "TokenStream.h"
#include "Expr.h"
#include "Stmt.h"

struct Stmt;
class ParserException;

class Parser
{
	TokenStream stream;
	std::string_view source;
	std::string path;
	bool exceptions;

	// Expression recursive-descent methods
	[[nodiscard]] ExprPtr assignment();			// =
	[[nodiscard]] ExprPtr logicalOr();			// ||
	[[nodiscard]] ExprPtr logicalAnd();			// &&
	[[nodiscard]] ExprPtr equality();			// ==, !=
	[[nodiscard]] ExprPtr bitwiseOr();			// |
	[[nodiscard]] ExprPtr bitwiseXor();			// ^
	[[nodiscard]] ExprPtr bitwiseAnd();			// &
	[[nodiscard]] ExprPtr bitShift();			// << and >>
	[[nodiscard]] ExprPtr relational();			// <, <=, >, >=
	[[nodiscard]] ExprPtr addition();			// +, -
	[[nodiscard]] ExprPtr factor();				// *, /, %
	[[nodiscard]] ExprPtr unary();				// +, -, *, &, ++, --
	[[nodiscard]] ExprPtr call();
	[[nodiscard]] ExprPtr term();				// Identifiers, Literals, ( Expr* ) groupings and switch expressions

	// Switch Expression methods (belongs to expressions)
	[[nodiscard]] CaseArm parseCase();


	// Expression parser
	[[nodiscard]] ExprPtr parseExpression();

	// Statement methods
	[[nodiscard]] StmtPtr parseExpressionStmt();
	[[nodiscard]] StmtPtr parseBlockStmt();
	[[nodiscard]] BlockStmt parseBlock();
	[[nodiscard]] StmtPtr parseReturnStmt();
	[[nodiscard]] StmtPtr parseYieldStmt();
	[[nodiscard]] StmtPtr parseIfStmt();
	[[nodiscard]] StmtPtr parseWhileStmt();
	[[nodiscard]] StmtPtr parseDeclarationStmt();
	[[nodiscard]] DeclarationStmt parseDeclaration();
	[[nodiscard]] FunctionDeclarationTail parseFunctionDeclarationTail();
	[[nodiscard]] VariableDeclarationTail parseVariableDeclarationTail();
	[[nodiscard]] StmtPtr parseForStmt();

	// Statement parser
	[[nodiscard]] StmtPtr parseStatement();
	void parseStatementRecovering(std::vector<StmtPtr>& statements, bool inBlock);
	void synchronizeStatement(std::size_t start, bool inBlock);
	void reportException(const ParserException& exception);

	[[nodiscard]] std::string_view getSourcePath() const
	{
		return this->path;
	}

	// Return a reference to the source string
	[[nodiscard]] std::string_view getSource() const
	{
		return this->source;
	}

	public:
		/// @brief Primary Parser object constructor<br>
		/// @param TOKENLIST const std::vector<Token> &TOKENLIST
		/// @param SOURCE const std::string &SOURCE
		[[nodiscard]] Parser(const std::vector<Token> &TOKENLIST, const std::string &SOURCE, const std::string_view SOURCEPATH)
			: stream(TOKENLIST, SOURCE, SOURCEPATH), source(SOURCE), path(SOURCEPATH)
		{
			// No exceptions encountered yet
			exceptions = false;
		}

		[[nodiscard]] std::vector<StmtPtr> parse();	// Public Statement parser entry point

		// Determine if we have reached the end of the token stream
		[[nodiscard]] bool isAtEnd() const
		{
			return stream.isAtEnd();
		}

		[[nodiscard]] bool hadExceptions() const {
			return exceptions;
		}
		
		void setExceptionOccurred()
		{
			this->exceptions = true;
		}
};

#endif
