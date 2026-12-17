#include <iostream>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

#include <CppUnitTest.h>

#include "Exceptions\ParserException.h"
#include "Parser\Headers\Parser.h"
#include "Scanner\Headers\Scanner.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
	struct ParseResult
	{
		std::vector<StmtPtr> statements;
		std::string diagnostics;
		bool hadErrors;
	};

	ParseResult parseSource(const std::string& source)
	{
		Scanner scanner(source, "test.gnv");
		const std::vector<Token> tokens = scanner.scan();
		Parser parser(tokens, source, "test.gnv");
		std::ostringstream diagnostics;
		std::streambuf* previous = std::cerr.rdbuf(diagnostics.rdbuf());
		std::vector<StmtPtr> statements;
		try
		{
			statements = parser.parse();
		}
		catch (...)
		{
			std::cerr.rdbuf(previous);
			throw;
		}
		std::cerr.rdbuf(previous);
		return { std::move(statements), diagnostics.str(), parser.hadExceptions() };
	}

	std::size_t countErrors(const std::string& diagnostics)
	{
		std::size_t count = 0;
		std::size_t position = 0;
		while ((position = diagnostics.find("error: ", position)) != std::string::npos)
		{
			++count;
			position += 7;
		}
		return count;
	}
}

TEST_CLASS(ParserRecoveryTests)
{
public:
	TEST_METHOD(ReportsPathBeforeRedErrorPrefix)
	{
		const auto result = parseSource("int x = ; int y = ;");
		Assert::IsTrue(result.hadErrors);
		const std::string prefix = "test.gnv: \033[38;2;220;90;90merror: \033[0m";
		Assert::IsTrue(result.diagnostics.starts_with(prefix));
		const auto second = result.diagnostics.find(prefix, prefix.size());
		Assert::IsTrue(second != std::string::npos);
		Assert::AreEqual(std::size_t(2), countErrors(result.diagnostics));
	}

	TEST_METHOD(TokenStreamExceptionsOwnPath)
	{
		const std::string source = "name";
		Scanner scanner(source);
		const auto tokens = scanner.scan();
		TokenStream stream(tokens, source, std::string("stream.gnv"));
		try
		{
			(void)stream.consume(Token::TokenType::SEMICOLON, "expected semicolon");
			Assert::Fail(L"Expected a parser exception.");
		}
		catch (const ParserException& error)
		{
			Assert::IsTrue(error.getSourcePath() == "stream.gnv");
			Assert::IsTrue(error.getLocation().has_value());
		}
		try
		{
			(void)stream.previous();
			Assert::Fail(L"Expected a parser exception.");
		}
		catch (const ParserException& error)
		{
			Assert::IsTrue(error.getSourcePath() == "stream.gnv");
			Assert::IsFalse(error.getLocation().has_value());
		}
	}

	TEST_METHOD(RecoversInNestedBlocksAndKeepsFollowingStatements)
	{
		const auto result = parseSource("int f() { if (1) { while (1) { int x = ; int y = 2; } int z = 3; } return 0; } int after = 4;");
		Assert::IsTrue(result.hadErrors);
		Assert::AreEqual(std::size_t(1), countErrors(result.diagnostics));
		Assert::AreEqual(std::size_t(2), result.statements.size());
		const auto& function = std::get<DeclarationStmt>(result.statements[0]->node);
		const auto& body = std::get<BlockStmt>(std::get<FunctionDeclarationTail>(function.tail).body);
		Assert::AreEqual(std::size_t(2), body.stmtList.size());
		const auto& outer = std::get<BlockStmt>(std::get<IfStmt>(body.stmtList[0]->node).thenBody->node);
		Assert::AreEqual(std::size_t(2), outer.stmtList.size());
		const auto& inner = std::get<BlockStmt>(std::get<WhileStmt>(outer.stmtList[0]->node).loopBody->node);
		Assert::AreEqual(std::size_t(1), inner.stmtList.size());
		Assert::IsTrue(std::get<DeclarationStmt>(inner.stmtList[0]->node).name.getLexeme() == "y");
	}

	TEST_METHOD(DoesNotSkipStatementAfterConsumedSemicolon)
	{
		const auto result = parseSource("int f() { x + 1; int y = 2; return 0; }");
		Assert::IsTrue(result.hadErrors);
		Assert::AreEqual(std::size_t(1), countErrors(result.diagnostics));
		const auto& body = std::get<BlockStmt>(std::get<FunctionDeclarationTail>(std::get<DeclarationStmt>(result.statements.at(0)->node).tail).body);
		Assert::AreEqual(std::size_t(2), body.stmtList.size());
	}

	TEST_METHOD(RecoversInsideSwitchCaseBlock)
	{
		const auto result = parseSource("int f() { int x = switch(1) { case 1 => { int bad = ; yield 2; } case 2 => 3; }; return 0; }");
		Assert::IsTrue(result.hadErrors);
		Assert::AreEqual(std::size_t(1), countErrors(result.diagnostics));
		const auto& body = std::get<BlockStmt>(std::get<FunctionDeclarationTail>(std::get<DeclarationStmt>(result.statements.at(0)->node).tail).body);
		Assert::AreEqual(std::size_t(2), body.stmtList.size());
		const auto& variable = std::get<VariableDeclarationTail>(std::get<DeclarationStmt>(body.stmtList[0]->node).tail);
		const auto& switchExpr = std::get<SwitchExpr>(variable.initializer->node);
		Assert::AreEqual(std::size_t(2), switchExpr.arms.size());
		const auto& caseBlock = std::get<CaseBlock>(switchExpr.arms[0].body);
		Assert::AreEqual(std::size_t(1), caseBlock.statements.size());
		Assert::IsTrue(std::holds_alternative<YieldStmt>(caseBlock.statements[0]->node));
	}

	TEST_METHOD(UnexpectedTopLevelBraceDoesNotBlockRecovery)
	{
		const auto result = parseSource("} int x = 1;");
		Assert::IsTrue(result.hadErrors);
		Assert::AreEqual(std::size_t(1), countErrors(result.diagnostics));
		Assert::AreEqual(std::size_t(1), result.statements.size());
	}

	TEST_METHOD(MissingSemicolonBeforeBraceKeepsOuterBlock)
	{
		const auto result = parseSource("int f() { if (1) { int x = 1 } return 0; } int after = 2;");
		Assert::IsTrue(result.hadErrors);
		Assert::AreEqual(std::size_t(1), countErrors(result.diagnostics));
		Assert::AreEqual(std::size_t(2), result.statements.size());
		const auto& body = std::get<BlockStmt>(std::get<FunctionDeclarationTail>(std::get<DeclarationStmt>(result.statements[0]->node).tail).body);
		Assert::AreEqual(std::size_t(2), body.stmtList.size());
		Assert::IsTrue(std::holds_alternative<ReturnStmt>(body.stmtList[1]->node));
	}

	TEST_METHOD(ValidNestedBlocksRemainUnchanged)
	{
		const auto result = parseSource("int f() { while (1) { int x = 1; } return 0; }");
		Assert::IsFalse(result.hadErrors);
		Assert::AreEqual(std::size_t(0), countErrors(result.diagnostics));
		const auto& body = std::get<BlockStmt>(std::get<FunctionDeclarationTail>(std::get<DeclarationStmt>(result.statements.at(0)->node).tail).body);
		Assert::AreEqual(std::size_t(2), body.stmtList.size());
	}

	TEST_METHOD(LiteralExpressionsPreserveOriginalTokens)
	{
		const std::string source = "int a = 42; int b = 1.5; int c = 'x'; int d = \"hi\"; int e = true; int f = false; int g = '';";
		const auto result = parseSource(source);
		Assert::IsFalse(result.hadErrors);
		const std::vector<std::pair<std::string, Token::TokenType>> expected = {
			{"42", Token::TokenType::INTEGER_LITERAL}, {"1.5", Token::TokenType::FLOAT_LITERAL},
			{"'x'", Token::TokenType::CHAR_LITERAL}, {"\"hi\"", Token::TokenType::STRING_LITERAL},
			{"true", Token::TokenType::TRUE}, {"false", Token::TokenType::FALSE},
			{"''", Token::TokenType::CHAR_LITERAL}
		};
		Assert::AreEqual(expected.size(), result.statements.size());
		for (std::size_t i = 0; i < expected.size(); ++i)
		{
			const auto& declaration = std::get<DeclarationStmt>(result.statements[i]->node);
			const auto& initializer = std::get<VariableDeclarationTail>(declaration.tail).initializer;
			const auto& literal = std::get<LiteralExpr>(initializer->node);
			const auto& spelling = expected[i].first;
			const bool quoted = spelling.front() == '\'' || spelling.front() == '"';
			const std::string expectedLexeme = quoted ? spelling.substr(1, spelling.size() - 2) : spelling;
			Assert::IsTrue(literal.literalToken.getType() == expected[i].second);
			Assert::IsTrue(literal.literalToken.getLexeme() == expectedLexeme);
			Assert::AreEqual(static_cast<int>(source.find(spelling)), literal.literalToken.getLocation().getIndex());
			Assert::AreEqual(spelling.size(), literal.literalToken.getLocation().getLength());
		}
		const auto& trueInitializer = std::get<VariableDeclarationTail>(std::get<DeclarationStmt>(result.statements[4]->node).tail).initializer;
		const auto& falseInitializer = std::get<VariableDeclarationTail>(std::get<DeclarationStmt>(result.statements[5]->node).tail).initializer;
		Assert::IsTrue(std::get<bool>(std::get<LiteralExpr>(trueInitializer->node).value));
		Assert::IsFalse(std::get<bool>(std::get<LiteralExpr>(falseInitializer->node).value));
	}

	TEST_METHOD(RecoversAcrossMultipleErrors)
	{
		const auto result = parseSource("int f() { int x = ; if (1) { int y = ; int z = 2; } return 0; }");
		Assert::IsTrue(result.hadErrors);
		Assert::AreEqual(std::size_t(2), countErrors(result.diagnostics));
		const auto& body = std::get<BlockStmt>(std::get<FunctionDeclarationTail>(std::get<DeclarationStmt>(result.statements.at(0)->node).tail).body);
		Assert::AreEqual(std::size_t(2), body.stmtList.size());
	}

	TEST_METHOD(SkipsNestedSwitchWithoutMistakingCaseSemicolonForBoundary)
	{
		const auto result = parseSource("int f() { int x = switch(1) { case => 1; case 2 => 2; }; int after = 3; }");
		Assert::IsTrue(result.hadErrors);
		Assert::AreEqual(std::size_t(1), countErrors(result.diagnostics));
		const auto& body = std::get<BlockStmt>(std::get<FunctionDeclarationTail>(std::get<DeclarationStmt>(result.statements.at(0)->node).tail).body);
		Assert::AreEqual(std::size_t(1), body.stmtList.size());
		Assert::IsTrue(std::get<DeclarationStmt>(body.stmtList[0]->node).name.getLexeme() == "after");
	}

	TEST_METHOD(RecoversAfterMalformedForHeaderAndBody)
	{
		const auto result = parseSource("int f() { for (int i = ; i < 2; i++) { int ignored = 0; } int after = 3; }");
		Assert::IsTrue(result.hadErrors);
		Assert::AreEqual(std::size_t(1), countErrors(result.diagnostics));
		const auto& body = std::get<BlockStmt>(std::get<FunctionDeclarationTail>(std::get<DeclarationStmt>(result.statements.at(0)->node).tail).body);
		Assert::AreEqual(std::size_t(1), body.stmtList.size());
		Assert::IsTrue(std::get<DeclarationStmt>(body.stmtList[0]->node).name.getLexeme() == "after");
	}
};
