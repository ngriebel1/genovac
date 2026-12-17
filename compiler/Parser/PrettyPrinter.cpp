#include <algorithm>
#include <array>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "Headers\PrettyPrinter.h"

namespace
{
struct TreeLayout
{
	std::vector<std::string> lines;
	std::size_t root;
	std::size_t width;
};

std::string joinLines(const std::vector<std::string>& lines)
{
	std::ostringstream output;
	for (std::size_t index = 0; index < lines.size(); ++index)
	{
		if (index != 0)
			output << '\n';
		output << lines[index];
	}
	return output.str();
}

std::string literalValueToString(const LiteralExpr::LiteralValue& value)
{
	return std::visit([](const auto& item) -> std::string
	{
		using Value = std::decay_t<decltype(item)>;
		if constexpr (std::is_same_v<Value, std::monostate>)
		{
			return "null";
		}
		else if constexpr (std::is_same_v<Value, std::string>)
		{
			return item;
		}
		else if constexpr (std::is_same_v<Value, char>)
		{
			return std::string(1, item);
		}
		else if constexpr (std::is_same_v<Value, void*>)
		{
			return item == nullptr ? "null" : "pointer";
		}
		else if constexpr (std::is_same_v<Value, bool>)
		{
			return item ? "true" : "false";
		}
		else
		{
			std::ostringstream output;
			output << item;
			return output.str();
		}
	}, value);
}

std::vector<char> blankLine(std::size_t width)
{
	return std::vector<char>(width, ' ');
}

std::string place(const std::string& value, std::size_t width, std::size_t offset)
{
	std::string line(width, ' ');
	if (offset < width)
		line.replace(offset, std::min(value.size(), width - offset), value.substr(0, width - offset));
	return line;
}

void appendPaddedAt(
	std::vector<std::string>& output,
	const std::vector<std::string>& childLines,
	std::size_t offset,
	std::size_t width,
	std::size_t startRow)
{
	for (std::size_t row = 0; row < childLines.size(); ++row)
	{
		while (output.size() <= startRow + row)
			output.emplace_back();

		std::string combined = output[startRow + row].size() == width
			? output[startRow + row]
			: std::string(width, ' ');
		const std::string& childLine = childLines[row];
		for (std::size_t column = 0; column < childLine.size() && offset + column < width; ++column)
		{
			if (childLine[column] != ' ')
				combined[offset + column] = childLine[column];
		}
		output[startRow + row] = std::move(combined);
	}
}

void appendPadded(
	std::vector<std::string>& output,
	const std::vector<std::string>& childLines,
	std::size_t offset,
	std::size_t width)
{
	appendPaddedAt(output, childLines, offset, width, output.size());
}

TreeLayout layoutNode(const std::string& label, const std::vector<TreeLayout>& children)
{
	if (children.empty())
		return { {label}, label.size() / 2, label.size() };

	std::vector<std::size_t> offsets(children.size());
	std::size_t nextOffset = 0;
	for (std::size_t index = 0; index < children.size(); ++index)
	{
		offsets[index] = nextOffset;
		nextOffset += children[index].width + 4;
	}

	const std::size_t firstRoot = offsets.front() + children.front().root;
	const std::size_t lastIndex = children.size() - 1;
	const std::size_t lastRoot = offsets[lastIndex] + children[lastIndex].root;
	std::size_t root = (firstRoot + lastRoot) / 2;
	const std::size_t leftPadding = label.size() / 2 > root ? label.size() / 2 - root : 0;
	std::size_t width = nextOffset - 4 + leftPadding;
	root += leftPadding;
	width = std::max(width, root - label.size() / 2 + label.size());

	std::vector<std::string> lines;
	lines.push_back(place(label, width, root - label.size() / 2));
	lines.push_back(place("|", width, root));

	if (children.size() == 1)
	{
		appendPadded(lines, children.front().lines, leftPadding, width);
		return { std::move(lines), root, width };
	}

	std::vector<char> branches = blankLine(width);
	const std::size_t leftmostRoot = firstRoot + leftPadding;
	const std::size_t rightmostRoot = lastRoot + leftPadding;
	for (std::size_t index = std::min(root, leftmostRoot);
		index <= std::max(root, rightmostRoot) && index < branches.size(); ++index)
	{
		branches[index] = '-';
	}
	lines.emplace_back(branches.begin(), branches.end());

	std::vector<char> childBranches = blankLine(width);
	for (std::size_t index = 0; index < children.size(); ++index)
	{
		const std::size_t branch = offsets[index] + children[index].root + leftPadding;
		if (branch < childBranches.size())
			childBranches[branch] = '|';
	}
	lines.emplace_back(childBranches.begin(), childBranches.end());

	const std::size_t childStartRow = lines.size();
	for (std::size_t index = 0; index < children.size(); ++index)
		appendPaddedAt(lines, children[index].lines, offsets[index] + leftPadding, width, childStartRow);

	return { std::move(lines), root, width };
}

TreeLayout layoutBinary(const std::string& label, const Expr& leftExpression, const Expr& rightExpression);
TreeLayout layout(const Expr& expression);
TreeLayout layout(const Stmt& statement);
TreeLayout layout(const DeclarationStmt& declaration);
TreeLayout layout(const VariableDeclarationTail& tail);
TreeLayout layout(const FunctionDeclarationTail& tail);

TreeLayout layoutChild(const ExprPtr& expression, const std::string& nullLabel = "<null>")
{
	return expression ? layout(*expression) : layoutNode(nullLabel, {});
}

TreeLayout layoutChild(const StmtPtr& statement)
{
	return statement ? layout(*statement) : layoutNode("<null>", {});
}

TreeLayout layout(const DeclarationStmt& declaration)
{
	std::vector<TreeLayout> children;
	if (!declaration.modifiers.empty())
	{
		std::string modifiers = "Modifiers:";
		for (const Token& modifier : declaration.modifiers)
			modifiers += " " + std::string(modifier.getLexeme());
		children.push_back(layoutNode(modifiers, {}));
	}
	children.push_back(layoutNode("Type: " + std::string(declaration.type.getLexeme())
		+ std::string(declaration.ptrDepth, '*'), {}));
	children.push_back(layoutNode("Name: " + std::string(declaration.name.getLexeme()), {}));
	children.push_back(std::visit([](const auto& tail) -> TreeLayout
	{
		return layout(tail);
	}, declaration.tail));

	return layoutNode("DeclarationStatement", children);
}

TreeLayout layout(const VariableDeclarationTail& tail)
{
	if (!tail.initializer)
		return layoutNode("VariableDeclarationTail", {});
	return layoutNode("VariableDeclarationTail", {
		layoutNode("Initializer", { layoutChild(tail.initializer) })
	});
}

TreeLayout layout(const FunctionDeclarationTail& tail)
{
	return std::visit([](const auto& body) -> TreeLayout
	{
		using Body = std::decay_t<decltype(body)>;
		if constexpr (std::is_same_v<Body, BlockStmt>)
		{
			std::vector<TreeLayout> statements;
			for (const StmtPtr& statement : body.stmtList)
				statements.push_back(layoutChild(statement));
			return layoutNode("FunctionBlockBody", statements);
		}
		else
			return layoutNode("FunctionExpressionBody", { layoutChild(body) });
	}, tail.body);
}

TreeLayout layoutBinary(const std::string& label, const Expr& leftExpression, const Expr& rightExpression)
{
	const TreeLayout left = layout(leftExpression);
	const TreeLayout right = layout(rightExpression);
	const std::size_t rightOffset = left.width + 4;
	std::size_t leftRoot = left.root;
	std::size_t rightRoot = rightOffset + right.root;
	std::size_t root = (leftRoot + rightRoot) / 2;
	const std::size_t leftPadding = label.size() / 2 > root ? label.size() / 2 - root : 0;
	std::size_t width = rightOffset + right.width + leftPadding;
	root += leftPadding;
	leftRoot += leftPadding;
	rightRoot += leftPadding;
	const std::size_t labelEnd = root - label.size() / 2 + label.size();
	width = std::max(width, labelEnd);

	std::vector<std::string> lines;
	lines.push_back(place(label, width, root - label.size() / 2));
	lines.push_back(place("|", width, root));
	std::vector<char> branches = blankLine(width);
	for (std::size_t index = leftRoot; index <= rightRoot && index < branches.size(); ++index)
		branches[index] = '-';
	lines.emplace_back(branches.begin(), branches.end());

	std::vector<char> childBranches = blankLine(width);
	childBranches[leftRoot] = '|';
	childBranches[rightRoot] = '|';
	lines.emplace_back(childBranches.begin(), childBranches.end());

	const std::size_t childOffset = lines.size();
	appendPadded(lines, left.lines, leftPadding, width);
	appendPaddedAt(lines, right.lines, rightOffset + leftPadding, width, childOffset);
	return { std::move(lines), root, width };
}

TreeLayout layoutDeclarationHeader()
{
	return layoutNode("Declaration details: pending", {});
}

TreeLayout layout(const Stmt& statement)
{
	return std::visit([](const auto& node) -> TreeLayout
	{
		using Node = std::decay_t<decltype(node)>;
		if constexpr (std::is_same_v<Node, YieldStmt>)
		{
			if (!node.expression)
				return layoutNode("YieldStatement", {});
			return layoutNode("YieldStatement", { layout(*node.expression) });
		}
		else if constexpr (std::is_same_v<Node, ExpressionStmt>)
		{
			if (!node.expression)
				return layoutNode("ExpressionStatement", {});
			return layoutNode("ExpressionStatement", { layout(*node.expression) });
		}
		else if constexpr (std::is_same_v<Node, BlockStmt>)
		{
			std::vector<TreeLayout> children;
			children.reserve(node.stmtList.size());
			for (const StmtPtr& child : node.stmtList)
				children.push_back(layoutChild(child));
			return layoutNode("Block", children);
		}
		else if constexpr (std::is_same_v<Node, ReturnStmt>)
		{
			if (!node.expression)
				return layoutNode("ReturnStatement", {});
			return layoutNode("ReturnStatement", { layout(*node.expression) });
		}
		else if constexpr (std::is_same_v<Node, IfStmt>)
		{
			std::vector<TreeLayout> children;
			children.push_back(layoutNode("Condition", { layoutChild(node.condition) }));
			children.push_back(layoutNode("Then", { layoutChild(node.thenBody) }));
			if (node.elseBody)
				children.push_back(layoutNode("Else", { layoutChild(node.elseBody) }));
			return layoutNode("IfStatement", children);
		}
		else if constexpr (std::is_same_v<Node, WhileStmt>)
		{
			return layoutNode("WhileStatement", {
				layoutNode("Condition", { layoutChild(node.condition) }),
				layoutNode("Body", { layoutChild(node.loopBody) })
			});
		}
		else if constexpr (std::is_same_v<Node, ForStmt>)
		{
			TreeLayout initializer = std::visit([](const auto& value) -> TreeLayout
			{
				using Initializer = std::decay_t<decltype(value)>;
				if constexpr (std::is_same_v<Initializer, std::monostate>)
					return layoutNode("Initializer: none", {});
				else if constexpr (std::is_same_v<Initializer, ExprPtr>)
					return layoutNode("Initializer", { layoutChild(value) });
				else
					return layoutNode("Initializer", { layout(value) });
			}, node.initializer);

			return layoutNode("ForStatement", {
				std::move(initializer),
				layoutNode("Condition", { layoutChild(node.condition) }),
				layoutNode("Action", { layoutChild(node.action) }),
				layoutNode("Body", { layoutChild(node.loopBody) })
			});
		}
		else if constexpr (std::is_same_v<Node, AssignmentStmt>)
			return layoutNode("AssignmentStatement", {
				layoutNode(std::string(node.assignment.assignOp.getLexeme()), {
					layoutChild(node.assignment.target),
					layoutChild(node.assignment.expression)
				})
			});
		else
			return layout(node);
	}, statement.node);
}

TreeLayout layout(const Expr& expression)
{
	return std::visit([](const auto& node) -> TreeLayout
	{
		using Node = std::decay_t<decltype(node)>;
		if constexpr (std::is_same_v<Node, LiteralExpr>)
		{
			const std::string label = literalValueToString(node.value);
			return { {label}, label.size() / 2, label.size() };
		}
		else if constexpr (std::is_same_v<Node, VariableExpr>)
		{
			const std::string label(node.name.getLexeme());
			return { {label}, label.size() / 2, label.size() };
		}
		else if constexpr (std::is_same_v<Node, GroupingExpr>)
		{
			const TreeLayout child = layoutChild(node.grouping);
			const std::string label = "Grouping";
			const std::size_t childOffset = label.size() / 2 > child.root
				? label.size() / 2 - child.root
				: 0;
			const std::size_t root = childOffset + child.root;
			const std::size_t width = std::max(label.size(), childOffset + child.width);
			std::vector<std::string> lines;
			lines.push_back(place(label, width, root - label.size() / 2));
			lines.push_back(place("|", width, root));
			appendPadded(lines, child.lines, childOffset, width);
			return { std::move(lines), root, width };
		}
		else if constexpr (std::is_same_v<Node, CallExpr>)
		{
			std::vector<TreeLayout> arguments;
			arguments.reserve(node.arguments.size());
			for (const ExprPtr& argument : node.arguments)
				arguments.push_back(layoutChild(argument));
			return layoutNode("CallExpression", {
				layoutNode("Callee", { layoutChild(node.callee) }),
				layoutNode("Arguments", arguments)
			});
		}
		else if constexpr (std::is_same_v<Node, UnaryExpr>)
		{
			const std::string fixity = node.fixity == UnaryFixity::PREFIX ? "Prefix" : "Postfix";
			return layoutNode("Unary " + fixity + ": " + std::string(node.unaryOp.getLexeme()),
				{ layoutChild(node.operand) });
		}
		else if constexpr (std::is_same_v<Node, AssignmentExpr>)
		{
			return layoutBinary(std::string(node.assignOp.getLexeme()), *node.target, *node.expression);
		}
		else if constexpr (std::is_same_v<Node, LogicalExpr>)
		{
			return layoutBinary(std::string(node.logicalOp.getLexeme()), *node.lhs, *node.rhs);
		}
		else if constexpr (std::is_same_v<Node, EqualityExpr>)
		{
			return layoutBinary(std::string(node.equalityOp.getLexeme()), *node.lhs, *node.expression);
		}
		else if constexpr (std::is_same_v<Node, ComparisonExpr>)
		{
			return layoutBinary(std::string(node.comparisonOp.getLexeme()), *node.lhs, *node.expression);
		}
		else if constexpr (std::is_same_v<Node, BitwiseExpr>)
		{
			return layoutBinary(std::string(node.bitwiseOp.getLexeme()), *node.lhs, *node.rhs);
		}
		else if constexpr (std::is_same_v<Node, BinaryExpr>)
		{
			return layoutBinary(std::string(node.op.getLexeme()), *node.left, *node.right);
		}
		else
		{
			std::vector<TreeLayout> children;
			children.push_back(layoutNode("Selector", { layoutChild(node.selector) }));

			for (const CaseArm& arm : node.arms)
			{
				std::vector<TreeLayout> armChildren;
				if (arm.label)
					armChildren.push_back(layoutNode("Case", { layoutChild(arm.label) }));
				else
					armChildren.push_back(layoutNode("Default", {}));

				armChildren.push_back(std::visit([](const auto& body) -> TreeLayout
				{
					using Body = std::decay_t<decltype(body)>;
					if constexpr (std::is_same_v<Body, ExprPtr>)
						return layoutNode("Result", { layoutChild(body) });
					else
					{
						std::vector<TreeLayout> statements;
						for (const StmtPtr& statement : body.statements)
							statements.push_back(layoutChild(statement));
						return layoutNode("Block", statements);
					}
				}, arm.body));

				children.push_back(layoutNode("Arm", armChildren));
			}

			return layoutNode("SwitchExpression", children);
		}
	}, expression.node);
}
}

std::string PrettyPrinter::format(const std::vector<StmtPtr>& statements)
{
	std::vector<std::string> lines;
	bool firstStatement = true;
	for (const StmtPtr& statement : statements)
	{
		if (!firstStatement)
			lines.emplace_back();

		const TreeLayout tree = statement ? layout(*statement) : layoutNode("<null>", {});
		lines.insert(lines.end(), tree.lines.begin(), tree.lines.end());
		firstStatement = false;
	}
	return joinLines(lines);
}

std::string PrettyPrinter::format(const Stmt& statement)
{
	return joinLines(layout(statement).lines);
}

std::string PrettyPrinter::format(const Expr& expression)
{
	return joinLines(layout(expression).lines);
}
