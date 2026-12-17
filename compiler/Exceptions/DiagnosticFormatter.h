#ifndef DIAGNOSTICFORMATTER_H_
#define DIAGNOSTICFORMATTER_H_

#include <algorithm>
#include <optional>
#include <format>
#include <string>
#include <string_view>

#include "../Scanner/Headers/Location.h"

namespace DiagnosticFormatter
{
	inline std::string errorPrefix( const std::string_view path )
	{
		std::string prefix;
		if (!path.empty())
		{
			prefix.append( path );
			prefix.append( " - " );
		}

		prefix.append( "\033[38;2;220;90;90merror: \033[0m" );
		
		return prefix;
	}

	inline std::optional<std::size_t> getLineStart(
		const std::string_view source, const int lineNumber )
	{
		if (lineNumber < 1)
		{
			return std::nullopt;
		}

		std::size_t start = 0;
		for (int line = 1; line < lineNumber; ++line)
		{
			const auto newline = source.find( '\n', start );

			if (newline == std::string_view::npos)
			{
				return std::nullopt;
			}

			start = newline + 1;
		}
		return start;
	}

	inline std::optional<std::string_view> getSourceLine(
		const std::string_view source, const int lineNumber )
	{
		const auto start = getLineStart( source, lineNumber );
		if (!start)
		{
			return std::nullopt;
		}

		const auto newline = source.find( '\n', *start );

		const auto end = newline == std::string_view::npos ? source.size() : newline;

		std::size_t length = end - *start;

		if (length > 0 && source[*start + length - 1] == '\r')
		{
			--length;
		}

		return source.substr( *start, length );
	}

	// Source locations remain byte-based; diagnostics use four-column tab stops.
	inline constexpr std::size_t tabWidth = 4;

	inline std::string expandTabs( const std::string_view text )
	{
		std::string expanded;
		for (const char ch : text)
		{
			if (ch == '\t')
			{
				expanded.append( tabWidth - expanded.size() % tabWidth, ' ' );
			}
			else
			{
				expanded.push_back( ch );
			}
		}
		return expanded;
	}

	inline std::size_t displayOffset( const std::string_view line, const std::size_t byteOffset )
	{
		return expandTabs( line.substr( 0, std::min( byteOffset, line.size() ) ) ).size();
	}

	inline std::string formatHeading(
		const std::string_view message, const Location& location, const std::size_t column )
	{
		std::string formatted( message );
		formatted.append( " [Line " );
		formatted.append( std::to_string( location.getLine() ) );
		formatted.append( ": Char " );
		formatted.append( std::to_string( column ) );
		formatted.push_back( ']' );
		return formatted;
	}

	inline std::string formatScanner(
		const std::string_view message, const std::string_view source, const Location& location )
	{
		const auto sourceLine = getSourceLine( source, location.getLine() );
		const std::size_t rawColumn = location.getChar() > 0
			? static_cast<std::size_t>( location.getChar() - 1 ) : 0;
		const std::size_t column = sourceLine
			? displayOffset( *sourceLine, rawColumn ) + 1
			: static_cast<std::size_t>( std::max( location.getChar(), 0 ) );
		std::string formatted = formatHeading( message, location, column );
		if (!sourceLine)
		{
			return formatted;
		}

		const std::size_t underlineStart = std::min( rawColumn, sourceLine->size() );
		const std::size_t byteLength = std::min(
			std::max<std::size_t>( location.getLength(), 1 ), sourceLine->size() - underlineStart );
		const std::size_t visualStart = displayOffset( *sourceLine, underlineStart );
		const std::size_t visualEnd = displayOffset( *sourceLine, underlineStart + byteLength );
		const std::string loc = "@L" + std::to_string( location.getLine() ) + ":C" + std::to_string( column );

		formatted.append( std::format( "\n{:>16} {}\n", loc, "\033[90m|\033[0m" ) );
		formatted.append( std::format( "{:>16} {} ", "", "\033[90m|\033[0m" ) );
		formatted.append( expandTabs( *sourceLine ) );
		formatted.push_back( '\n' );
		formatted.append( std::format( "{:>16} {} ", "", "\033[90m|\033[0m" ) );
		formatted.append( visualStart, ' ' );
		formatted.append( "\033[38;2;220;90;90m" );
		formatted.append( std::max<std::size_t>( visualEnd - visualStart, 1 ), '~' );
		formatted.append( "\033[0m" );
		return formatted;
	}

	inline std::string formatRange(
		const std::string_view message, const std::string_view source,
		const Location& location, const std::size_t underlineLength )
	{
		const auto firstLineStart = getLineStart( source, location.getLine() );
		const auto firstLine = getSourceLine( source, location.getLine() );
		const std::size_t rawColumn = location.getChar() > 0
			? static_cast<std::size_t>( location.getChar() - 1 ) : 0;
		const std::size_t column = firstLine
			? displayOffset( *firstLine, rawColumn ) + 1
			: static_cast<std::size_t>( std::max( location.getChar(), 0 ) );
		std::string formatted = formatHeading( message, location, column );

		if (!firstLineStart)
		{
			return formatted;
		}

		const std::size_t start = location.getIndex() > 0
			? static_cast<std::size_t>( location.getIndex() )
			: 0;

		const std::size_t clampedStart = std::min( start, source.size() );

		const std::size_t end = underlineLength > source.size() - clampedStart
			? source.size()
			: clampedStart + underlineLength;

		std::size_t lineStart = *firstLineStart;

		int lineNumber = location.getLine();

		while (true)
		{
			const auto sourceLine = getSourceLine( source, lineNumber );

			if (!sourceLine)
			{
				break;
			}

			const std::size_t lineEnd = lineStart + sourceLine->size();

			std::size_t underlineStart = clampedStart > lineStart ? clampedStart - lineStart : 0;

			const std::size_t underlineEnd = end > lineStart
				? std::min( end - lineStart, sourceLine->size() )
				: 0;

			underlineStart = std::min( underlineStart, sourceLine->size() );

			const std::size_t visualStart = displayOffset( *sourceLine, underlineStart );
			const std::size_t visualEnd = displayOffset( *sourceLine, underlineEnd );
			std::string loc = "@L" + std::to_string( lineNumber ) + ":C" + std::to_string( visualStart + 1 );

			formatted.append( std::format( "\n{:<16} {}", loc, "\033[90m|\033[0m\n" ) );
			formatted.append( std::format( "{:<16} {} ", "", "\033[90m|\033[0m" ) );
			formatted.append( expandTabs( *sourceLine ) );
			formatted.push_back( '\n' );

			if (underlineEnd > underlineStart)
			{
				formatted.append( std::format( "{:16} {} ", "", "\033[90m|\033[0m" ) );
				formatted.append( visualStart, ' ' );
				formatted.append( "\033[38;2;220;90;90m" );
				formatted.append( visualEnd - visualStart, '~' );
				formatted.append( "\033[0m" );
			}

			if (underlineLength == 0 || lineEnd >= end)
			{
				break;
			}

			const auto newline = source.find( '\n', lineStart );
			
			if (newline == std::string_view::npos)
			{
				break;
			}

			lineStart = newline + 1;
			++lineNumber;
		}

		return formatted;
	}
}

#endif
