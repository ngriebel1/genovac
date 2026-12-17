#ifndef SEMANTICEXCEPTION_H_
#define SEMANTICEXCEPTION_H_

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "DiagnosticFormatter.h"
#include "../Scanner/Headers/Token.h"

class SemanticException : public std::runtime_error
{
	std::optional<Location> where;
	std::string path;

public:
	explicit SemanticException( const std::string_view message, const std::string_view sourcePath = {} )
		: std::runtime_error( std::string( message ) ), path( sourcePath )
	{}

	SemanticException( const std::string_view message, const std::string_view source,
		const std::string_view sourcePath, const Location& location )
		: std::runtime_error( DiagnosticFormatter::formatRange(
			message, source, location, std::max<std::size_t>( location.getLength(), 1 ) ) ),
		where( location ), path( sourcePath )
	{}

	SemanticException( const std::string_view message, const std::string_view source, const Location& location )
		: SemanticException( message, source, {}, location )
	{}

	SemanticException( const std::string_view message, const std::string_view source,
		const std::string_view sourcePath, const Token& token )
		: SemanticException( message, source, sourcePath, token.getLocation() )
	{}

	SemanticException( const std::string_view message, const std::string_view source, const Token& token )
		: SemanticException( message, source, {}, token.getLocation() )
	{}

	[[nodiscard]] const std::string& getSourcePath() const noexcept { return path; }

	[[nodiscard]] const std::optional<Location>& getLocation() const noexcept
	{
		return where;
	}
};

#endif