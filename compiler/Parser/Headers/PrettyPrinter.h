#ifndef PRETTYPRINTER_H_
#define PRETTYPRINTER_H_

#include <string>
#include <vector>

#include "Expr.h"
#include "Stmt.h"

class PrettyPrinter
{
public:
	[[nodiscard]] static std::string format(const std::vector<StmtPtr>& statements);
	[[nodiscard]] static std::string format(const Stmt& statement);
	[[nodiscard]] static std::string format(const Expr& expression);
};

#endif
