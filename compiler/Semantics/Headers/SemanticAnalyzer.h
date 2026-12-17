#ifndef SEMANTICANALYZER_H_
#define SEMANTICANALYZER_H_

// Standard Library dependencies
#include <vector>
#include <utility>
#include <string>
#include <string_view>

// Local dependencies
#include "../../Semantics/Headers/Scope.h"
#include "../../Parser/Headers/Stmt.h"
#include "../../Parser/Headers/Expr.h"
#include "../../Exceptions/SemanticException.h"

class SemanticAnalyzer
{
	// Analyzer variables
	std::vector<StmtPtr> statements;
	std::string_view source;
	std::string path;
	Scope globalScope;

	// Exception system
	bool exceptions;

	// private helper analyzers
	bool analyzeCaseBlock( const CaseBlock& block, Scope& scope );
	void analyzeExpression( const Expr& expression, Scope& scope );
	void analyzeFunction( const DeclarationStmt& statement, Scope& scope ) const;
	void analyzeStatement( const Stmt& statement, Scope& scope );
	void analyzeBlock( const BlockStmt& block, Scope& scope );
	void analyzeAssignment( const AssignmentExpr& assignment, Scope& scope );

	// Type analysis helpers
	[[nodiscard]] Type typeOfLiteral( const LiteralExpr& literal, const Scope& scope ) const;
	[[nodiscard]] const Type& typeOfVariable( const VariableExpr& variable, const Scope& scope ) const;
	[[nodiscard]] Type typeOfExpression( const Expr& expression, const Scope& scope );

	// private exception catch helper
	void catchException( const SemanticException& e );

	public:

		// Public primary constructor (expects std::vector<StmtPtr>& list, and a std::string_view source) 
		explicit SemanticAnalyzer(std::vector<StmtPtr> &STATEMENTS, const std::string_view SOURCE, const std::string_view PATH)
			: statements(std::move(STATEMENTS)), source(SOURCE), path(PATH), exceptions(false)
		{
			// Create the global scope
			globalScope = Scope();
		}

		// Public entry point to the semantic analyzer
		void analyze();

		// Public helper that determines if exceptions were thrown during analysis
		[[nodiscard]] bool hadExceptions() const { return exceptions; }

		// Public helper that retrieves source code as a string_view
		[[nodiscard]] std::string_view getSource() const { return source; }
		[[nodiscard]] std::string_view getSourcePath() const { return path; }
};

#endif