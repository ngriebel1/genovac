// Standard Library dependencies
#include <variant>
#include <string>
#include <utility>
#include <iostream>

// Local dependencies
#include "Headers/SemanticAnalyzer.h"
#include "../Exceptions/SemanticException.h"
#include "../Parser/Headers/Expr.h"
#include "../Parser/Headers/Stmt.h"
#include "Headers/Scope.h"

void SemanticAnalyzer::catchException( const SemanticException& e )
{
	// Flip exceptions if it is false
	if (!exceptions)
	{
		exceptions = true;
	}

	std::cerr << DiagnosticFormatter::errorPrefix( e.getSourcePath() ) << e.what() << '\n';
}

bool SemanticAnalyzer::analyzeCaseBlock( const CaseBlock& block, Scope& scope)
{
	// TODO: We will need to find a way to verify that all execution paths
	//		 yield a value (much like the way we solved requiring valid 
	//		 return statements in all functions that don't return void

	bool hasYieldStmt = false;

	try
	{
		// Analyze each statement in the case block
		for (const auto& stmt : block.statements)
		{
			if (std::holds_alternative<YieldStmt>(stmt->node))
			{
				// At least 1 yield statement found
				hasYieldStmt = true;
			}

			analyzeStatement( *stmt, scope );
		}

		return hasYieldStmt;
	}
	catch (const SemanticException& e)
	{
		catchException( e );
		return hasYieldStmt;
	}

}

void SemanticAnalyzer::analyzeAssignment( const AssignmentExpr& assignment, Scope& scope )
{
	// Assign the target's variable
	analyzeExpression( *assignment.target, scope );

	// Make sure the target is not const
	if (const auto& target = std::get_if<VariableExpr>( &assignment.target->node ))
	{
		if (const auto& targetVariable = scope.variableLookup(target->name.getLexeme().data()))
		{
			// Check if any of the modifiers are 'const'
			if (std::ranges::any_of(targetVariable->type.modifiers, [](const Token& modifier)
			{
				return modifier.getType() == Token::TokenType::CONST;
			}))
			{
				throw SemanticException(
					"Cannot assign a value to const variable '" + std::string( target->name.getLexeme().data() ) + "'",
					getSource(), getSourcePath(),
					target->name.getLocation()
				);
			}
		}
	}

	// Target is not const -- analyze the assignment expression
	analyzeExpression( *assignment.expression, scope );
}

void SemanticAnalyzer::analyzeExpression( const Expr& expression, Scope& scope )
{
	// Check literal expressions
	if (const auto* literal = std::get_if<LiteralExpr>(&expression.node))
	{
		// Nothing to do here yet (literals are always valid in this pass)
		// A next pass can check that the literal here matches a specified type,
		// but for now it is simply scope checking
		return;
	}

	// Check variable expressions
	if (const auto* variable = std::get_if<VariableExpr>(&expression.node))
	{
		(void)typeOfVariable( *variable, scope );
	}

	// Check unary expressions
	if (const auto* unary = std::get_if<UnaryExpr>(&expression.node))
	{
		analyzeExpression( *unary->operand, scope );
		return;
	}

	// Check grouping expressions
	if (const auto* group = std::get_if<GroupingExpr>( &expression.node ))
	{
		analyzeExpression( *group->grouping, scope );
		return;
	}

	// Check binary expressions
	if (const auto* binary = std::get_if<BinaryExpr>(&expression.node))
	{
		// Check left
		analyzeExpression( *binary->left, scope );

		// Check right
		analyzeExpression( *binary->right, scope );
		return;
	}

	// Check logical expressions
	if (const auto* logical = std::get_if<LogicalExpr>(&expression.node))
	{
		// Check left
		analyzeExpression( *logical->lhs, scope );

		// Check right
		analyzeExpression( *logical->rhs, scope );

		return;
	}

	// Check bitwise expressions
	if  (const auto* bitwise = std::get_if<BitwiseExpr>(&expression.node))
	{
		// Check left
		analyzeExpression( *bitwise->lhs, scope );

		// Check right
		analyzeExpression( *bitwise->rhs, scope );

		return;
	}

	// Check equality expressions
	if (const auto* equality = std::get_if<EqualityExpr>(&expression.node))
	{
		// Check left
		analyzeExpression( *equality->lhs, scope );

		// Check right
		analyzeExpression( *equality->expression, scope );

		return;
	}

	// Check comparison expressions
	if (const auto* comparison = std::get_if<ComparisonExpr>(&expression.node))
	{
		// Check left
		analyzeExpression( *comparison->lhs, scope );

		// Check right
		analyzeExpression( *comparison->expression, scope );

		return;
	}

	// Check assignment expressions
	if (const auto* assignment = std::get_if<AssignmentExpr>(&expression.node))
	{
		// Analyze this assignment expression
		analyzeAssignment( *assignment, scope );

		return;
	}

	// Check call expressions
	if (const auto* call = std::get_if<CallExpr>(&expression.node))
	{
		// ----------------------------------
		//   Name check & Parameter check
		// ----------------------------------

		const Token* tokenName = nullptr;

		// First check if the function exists in any ancestor scope (including the current scope)
		if (const auto* callee = std::get_if<VariableExpr>(&call->callee->node))
		{
			// Lookup the function by name (string)
			if (!scope.functionLookup(callee->name.getLexeme().data()))
			{
				throw SemanticException(
					"Call to non-existent function '" + std::string(callee->name.getLexeme().data()) + "' at",
					getSource(), getSourcePath(),
					callee->name.getLocation()
				);
			}

			// Get the address of the callee's name for exception reporting
			tokenName = &callee->name;
		}

		// TODO: If we add more callables in the future (methods, function pointers, etc), add them here
		else
		{
			throw SemanticException(
				"Unsupported or invalid call target",
				getSource(), getSourcePath(),
				call->location
			);
		}

		// ----------------------------------
		//   Parameter count check
		// ----------------------------------

		size_t totalArguments = 0;
		bool argumentCountMatches = false;

		// Check all arguments in the call expression
		for (const auto& argument : call->arguments)
		{
			// Increment argument counter
			++totalArguments;

			// Check the argument
			analyzeExpression( *argument, scope );
		}

		// If all arguments are valid, check if the number of arguments
		// is the expected number of arguments
		const auto& overloadList = scope.functionLookup( tokenName->getLexeme().data() );
		
		// Check each overload's parameter list size to our parameter list size
		for (const auto& overload : *overloadList)
		{
			// If we reach a function that has the same amount of
			// arguments in the overload list, as far as we know it
			// must be a match
			if (overload.parameters.size() == totalArguments)
			{
				argumentCountMatches = true;
			}
		}

		if (!argumentCountMatches)
		{
			throw SemanticException(
				"Missing/invalid parameters in call to function '" + std::string( tokenName->getLexeme().data() ) + "' at",
				getSource(), getSourcePath(),
				tokenName->getLocation()
			);
		}

		// ----------------------------------------
		//   Return type & parameter type check
		// ----------------------------------------

		// TODO: Type system
	}

	// Check switch expressions
	if (const auto* switchExpression = std::get_if<SwitchExpr>(&expression.node))
	{
		// We're going to need a new scope for the switch expression
		Scope switchScope = Scope( &scope);

		// Catch any semantic exceptions in our selector analysis
		try
		{
			// The selector, however, needs to retain the parent scope
			// (we cannot use a new variable as the selector)
			analyzeExpression( *switchExpression->selector, scope );
		}
		catch (const SemanticException &e)
		{
			catchException( e );
		}

		// Analyze all case arms
		for (const auto& arm : switchExpression->arms)
		{
			// Catch all expressions within the switch block
			try
			{
				// We're not a default?
				if (arm.label != nullptr)
				{
					// First analyze the label
					analyzeExpression( *arm.label, switchScope );
				}

				// Check if we're a block or an expr
				if (const auto* block = std::get_if<CaseBlock>( &arm.body ))
				{
					// If we get a false, there was no yield statement at all
					if (!analyzeCaseBlock( *block, switchScope ))
					{
						throw SemanticException(
							"Not all paths yield in case block starting at",
							getSource(), getSourcePath(),
							block->startLocation
						);
					}
				}
				else if (const auto* expr = std::get_if<ExprPtr>( &arm.body ))
				{
					analyzeExpression( **expr, switchScope );
				}
				// TODO: we're going to have to analyze all statements
				//		eventually we will need to make sure that all branches
				//		yield a value, but for now we can just verify the stmts	
			}
			catch (const SemanticException& e)
			{
				catchException( e );
			}
		}
	}
}

void SemanticAnalyzer::analyzeFunction( const DeclarationStmt& statement, Scope& scope) const
{
	if (const auto* function = std::get_if<FunctionDeclarationTail>(&statement.tail))
	{
		// Construct a function to be declared in scope
		Function fullFunction = {
			.returnType = Type {
				.modifiers = statement.modifiers,
				.type = statement.type,
				.ptrDepth = statement.ptrDepth
			},

			.name = std::string(statement.name.getLexeme()),
			.parameters = {}
		};

		// Construct the function's parameter list
		for (const auto& param : function->parameters)
		{
			fullFunction.parameters.push_back( Variable {
				.type = param.type,
				.name = param.name,
				.location = param.location,
				.value = nullptr
			} );
		}

		// Cannot declare?
		if (!scope.declare(std::move(fullFunction)))
		{
			// Duplicate function declaration encountered, throw
			throw SemanticException(
				"Duplicate function '" + std::string( statement.name.getLexeme() ) + "' declared at",
				getSource(), getSourcePath(),
				statement.name
			);
		}
	}
} 

void SemanticAnalyzer::analyzeBlock(const BlockStmt &block, Scope& scope)
{
	// Analyze all statements in the block
	for (const auto& statement : block.stmtList)
	{
		try
		{
			analyzeStatement( *statement, scope );
		}
		catch (const SemanticException &e)
		{
			catchException( e );
		}
	}
}

void SemanticAnalyzer::analyzeStatement( const Stmt& statement, Scope& scope )
{
	// Expression statement
	if (const auto* expressionStatement = std::get_if<ExpressionStmt>(&statement.node))
	{
		// Analyze the expression in the statement
		analyzeExpression( *expressionStatement->expression, scope );
	}
	// Assignment statement
	if (const auto* assignmentStatement  = std::get_if<AssignmentStmt>(&statement.node))
	{
		// Analyze this assignment statement
		analyzeAssignment( assignmentStatement->assignment, scope );
	}
	// Declaration statement
	if (const auto* declarationStatement = std::get_if<DeclarationStmt>(&statement.node))
	{
		// Function declaration
		if (const auto* function = std::get_if<FunctionDeclarationTail>(&declarationStatement->tail))
		{
			Scope functionScope( &scope, Type {
				.modifiers = declarationStatement->modifiers,
				.type = declarationStatement->type,
				.ptrDepth = declarationStatement->ptrDepth
			} );

			for (auto &param : function->parameters)
			{
				// Do we have a default value?
				if (param.value)
				{
					// Make sure the parameters used in the default values are valid
					// (existing variables or literals are valid)
					analyzeExpression( *param.value, functionScope );
				}

				// Make sure we don't get any duplicate variable
				// names in the parameter list. If none, add. 
				if (!functionScope.declare(
					Variable {
						.type = param.type,
						.name = param.name,
						.location = param.location,
						.value = nullptr
					}
				))
				{
					throw SemanticException(
						"Duplicate parameter '" + param.name + "' used in function parameter list at",
						getSource(), getSourcePath(),
						param.location
					);
				}
			}

			// Is the function body a block?
			if (const auto* body = std::get_if<BlockStmt>(&function->body))
			{
				// Analyze the block
				analyzeBlock( *body, functionScope );

				// TODO 1: Verify that there is valid return paths from this function
				// TODO 2: Verify that the expression being returned is the same as the expected 
				//		   return type
			}
			else if (const auto* body = std::get_if<ExprPtr>(&function->body))
			{
				analyzeExpression( **body, functionScope );

				// TODO: Verify that the body expression matches the return 
				//		 type of the function it belongs to
			}
		}

		// Variable declaration
		else if (const auto* variable = std::get_if<VariableDeclarationTail>( &declarationStatement->tail ))
		{
			if (variable->initializer)
			{
				// Check if the initializer is valid
				analyzeExpression( *variable->initializer, scope );
			}

			// Create the Variable struct and check if 
			// the name already exists in the current scope
			if (!scope.declare(
				Variable {
					.type = Type {
						.modifiers = declarationStatement->modifiers,
						.type = declarationStatement->type,
						.ptrDepth = declarationStatement->ptrDepth
					},

					.name = std::string( declarationStatement->name.getLexeme() ),
					.location = declarationStatement->name.getLocation(),
					.value = nullptr
				}
			))
			{
				// Variable already exists in the current scope
				throw SemanticException(
					"Duplicate variable '" + std::string( declarationStatement->name.getLexeme() ) + "' used in variable declaration at",
					getSource(), getSourcePath(),
					declarationStatement->name.getLocation()
				);
			}
		}
	}
	// If statement
	if (const auto* ifStatement = std::get_if<IfStmt>(&statement.node))
	{
		// Check the condition
		analyzeExpression( *ifStatement->condition, scope );
		
		// Branch scope
		Scope thenScope( &scope );

		// Check what kind of body it is (block or stmt)
		if (const auto *body = std::get_if<BlockStmt>(&ifStatement->thenBody->node))
		{
			// Block body?
			analyzeBlock( *body, thenScope );
		}
		else
		{
			// Statement body.
			analyzeStatement( *ifStatement->thenBody, thenScope );
		}

		// Check the else body if it exists
		if (ifStatement->elseBody)
		{
			Scope elseScope( &scope );

			// Check what kind of body the else branch has
			if (const auto *body = std::get_if<BlockStmt>(&ifStatement->elseBody->node))
			{
				analyzeBlock( *body, elseScope );
			}
			else
			{
				// Statement body
				analyzeStatement( *ifStatement->elseBody, elseScope );
			}
		}
	}
	// While statement
	if (const auto* whileStatement = std::get_if<WhileStmt>(&statement.node))
	{
		// Register a new scope for the while loop
		Scope whileScope = Scope( &scope );

		// Analyze our condition
		analyzeExpression( *whileStatement->condition, whileScope );

		// analyzeExpressionType( *whileStatement->condition, whileScope );

		// Is our body a block?
		if (const auto* block = std::get_if<BlockStmt>(&whileStatement->loopBody->node))
		{
			// Analyze all statements in the block
			for (const auto& statement : block->stmtList)
			{
				analyzeStatement( *statement, whileScope );

				// analyzeStatementType( *statement, whileScope );
			}
		}
		else
		{
			// Analyze non-block body
			analyzeStatement( *whileStatement->loopBody, whileScope );
		}
	}
	// For statement
	if (const auto* forStatement = std::get_if<ForStmt>(&statement.node))
	{
		// Register a new scope for the for loop
		Scope forScope = Scope( &scope );

		// Declaration initializer
		if (const auto* declarationInitializer = std::get_if<DeclarationStmt>(&forStatement->initializer))
		{
			// Get into the initializer's declaration tail
			if (const auto* declarationTail = std::get_if<VariableDeclarationTail>(&declarationInitializer->tail))
			{
				// Analyze the initializer's expression
				try
				{
					if (declarationTail->initializer != nullptr)
					{
						analyzeExpression( *declarationTail->initializer, forScope );
					}
				}
				catch (const SemanticException &e)
				{
					catchException( e );
				}


				// Declare the initializer target
				if (!forScope.declare(
						Variable {
							.type = Type {
								.modifiers = declarationInitializer->modifiers,
								.type = declarationInitializer->type,
								.ptrDepth = declarationInitializer->ptrDepth
						},

						.name = declarationInitializer->name.getLexeme().data(),
						.location = declarationInitializer->name.getLocation(),
						.value = nullptr // Cannot take ownership of the value ExprPtr without destroying 
										 // the currently existing one. That wouldn't leave anything for 
										 // future passes to evaluate
					}
				))
				{
					throw SemanticException(
						"Duplicate variable '" + std::string( declarationInitializer->name.getLexeme().data() ) + "' declared at",
						getSource(), getSourcePath(),
						declarationInitializer->name.getLocation()
					);
				}
			}
		}

		// Non-declaration assignment initializer
		else if (const auto* declarationInitializer = std::get_if<ExprPtr>(&forStatement->initializer))
		{
			try
			{
				analyzeExpression( **declarationInitializer, forScope );
			}
			catch (const SemanticException &e)
			{
				catchException( e );
			}
		}

		// Analyze the condition
		try
		{
			analyzeExpression( *forStatement->condition, forScope );
		}
		catch (const SemanticException &e)
		{
			catchException( e );
		}


		// Analyze the action
		try
		{
			analyzeExpression( *forStatement->action, forScope );
		}
		catch (const SemanticException &e)
		{
			catchException( e );
		}

		// Analyze the body
		if (const auto& forStatementBody = std::get_if<BlockStmt>(&forStatement->loopBody->node))
		{
			// If it's a block body, analyze all statements
			// in the block
			try
			{
				analyzeBlock( *forStatementBody, forScope );
			}
			catch (const SemanticException &e)
			{
				catchException( e );
			}

		}
		else
		{
			// Otherwise, analyze it as a statement
			try
			{
				analyzeStatement( *forStatement->loopBody, forScope );
			}
			catch (const SemanticException &e)
			{
				catchException( e );
			}
		}
	}
	// Return statement
	if (const auto* returnStatement = std::get_if<ReturnStmt>( &statement.node ))
	{
		if (returnStatement->expression)
		{
			// First make sure that the return expression is valid
			analyzeExpression( *returnStatement->expression, scope );
		}

		
		// analyzeReturnType( *returnStatement, scope );
		// NOTE: Return type of the enclosing function is stored in the enclosing functions scope
		//		 the return type parameter in the Scope constructor has a default of type VOID, with
		//		 a 0,0,0 location, no lexeme, and no literal. No ptrDepth, and no modifiers.
	}
	// Yield statement
	if (const auto* yieldStatement = std::get_if<YieldStmt>(&statement.node))
	{
		analyzeExpression( *yieldStatement->expression, scope );
	}
}

// PUBLIC ENTRY POINT
void SemanticAnalyzer::analyze()
{
	// ***************************************************************
	//   FIRST PASS - Top-level function registration
	//		(Design choice: Allow function use regardless
	//		 of where the function is implemented/defined/declared)
	// ***************************************************************

	for (const auto& statement : statements)
	{
		try
		{
			// Declaration statement?
			if (const auto* decl = std::get_if<DeclarationStmt>( &statement->node ))
			{
				analyzeFunction( *decl, globalScope );
			}
		}
		catch (const SemanticException& e)
		{
			catchException( e );
		}
	}

	// ***************************************************************
	//	SECOND PASS - Variable and parameter registration
	//		(Design choice: Here, declared variables and 
	//			default parameters are checked and registered.
	//			This allows default parameter values to exist)
	// ***************************************************************

	// 🐢
	for (const auto& statement : statements)
	{
		try
		{
			analyzeStatement( *statement, globalScope );
		}
		catch (const SemanticException& e)
		{
			catchException( e );
		}
	}

	// ***************************************************************
	//  THIRD PASS - Type checking
	//		( Here we will be verifying that specific variables are
	//			the correct type for their target, that functions 
	//			return the correct type in their return statement (and	
	//			also that there are return statements in all conditional
	//			execution branches (For example, if there is a return in
	//			an if statement, but no return in the else statement (and
	//			there is no return in the function's main scope), an
	//			exception should be thrown. Likewise, if an else has a 
	//			return statement and the if doesn't, and the function's
	//			main scope doesn't have one, an exception will be thrown.
	//			
	//		  This is also where expressions will be analyzed for 
	//			type adherence, that any operations are compatible with 
	//			eachother, and that variable declarations have a 
	//			compatible initializer type. all parameters are checked
	//			for type compatibility as well.
	// ***************************************************************


}
