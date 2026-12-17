#ifndef PARSEREXCEPTION_H_
#define PARSEREXCEPTION_H_

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "DiagnosticFormatter.h"
#include "../Scanner/Headers/Token.h"

class ParserException : public std::runtime_error
{
	std::optional<Location> where;
	std::string sourcePath;

	static std::size_t getTokenRangeLength(
		const Token& first,
		const Token& last )
	{
		const Location firstLocation = first.getLocation();
		const Location lastLocation = last.getLocation();

		if (firstLocation.getIndex() < 0
			|| lastLocation.getIndex() < firstLocation.getIndex())
		{
			return 0;
		}

		const auto start = static_cast<std::size_t>( firstLocation.getIndex() );
		const auto lastStart = static_cast<std::size_t>( lastLocation.getIndex() );
		const auto end = lastStart + lastLocation.getLength();

		return end > start ? end - start : 0;
	}

	public:
		explicit ParserException( const std::string_view message, const std::string_view path = {} )
			: std::runtime_error( std::string( message ) ), sourcePath( path )
		{}

		// A source location with no token to underline, such as an error at EOF.
		ParserException(
			const std::string_view message,
			const std::string_view source,
			const std::string_view path,
			const Location& location )
			: std::runtime_error( DiagnosticFormatter::formatRange( message, source, location, 0 ) ),
			where( location ), sourcePath( path )
		{}

		ParserException(
			const std::string_view message,
			const std::string_view source,
			const std::string_view path,
			const Token& token )
			: std::runtime_error( DiagnosticFormatter::formatRange(
				message,
				source,
				token.getLocation(),
				std::max<std::size_t>( token.getLocation().getLength(), 1 ) ) ),
			where( token.getLocation() ), sourcePath( path )
		{}

		// The range is inclusive: both first and last are underlined.
		ParserException(
			const std::string_view message,
			const std::string_view source,
			const std::string_view path,
			const Token& first,
			const Token& last )
			: std::runtime_error( DiagnosticFormatter::formatRange(
				message,
				source,
				first.getLocation(),
				getTokenRangeLength( first, last ) ) ),
			where( first.getLocation() ), sourcePath( path )
		{}

		[[nodiscard]] const std::string& getSourcePath() const noexcept { return sourcePath; }

		[[nodiscard]] const std::optional<Location>& getLocation() const noexcept
		{
			return where;
		}
};

#endif