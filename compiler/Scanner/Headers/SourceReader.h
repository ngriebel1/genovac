#ifndef SOURCEREADER_H_
#define SOURCEREADER_H_

// Library dependencies
#include <string>
#include <string_view>

// Local dependencies
#include "Location.h"

/// <summary>
///		Reads source text with `std::string_view` while tracking a `Location`
///		and supporting lookahead, advancement, and character classification.
/// </summary>
/// 
/// <remarks>
///		See also: <c>Location</c>
///		<author> Nicholas J. Griebel </author>
/// </remarks>
class SourceReader
{
	std::string source;
	std::string path;
	size_t sourceSize;
	Location at;

public:
	explicit SourceReader( std::string_view SOURCE, std::string_view PATH = {} )
		: source( SOURCE ), path( PATH ), sourceSize( SOURCE.length() ), at( 1, 1, 0 ) {}

	// Stream control methods
	char get();
	[[nodiscard]] char peek()		const;
	[[nodiscard]] char previous()	const;
	void advance();
	[[nodiscard]] bool isAtEnd()	const;

	// Character type checks
	[[nodiscard]] bool isEOF() const;
	[[nodiscard]] bool isEOF( char c ) const;
	[[nodiscard]] bool isAlpha() const;
	[[nodiscard]] bool isAlpha( char c ) const;
	[[nodiscard]] bool isNumber() const;
	[[nodiscard]] bool isNumber( char c ) const;
	[[nodiscard]] bool isDecimal() const;
	[[nodiscard]] bool isDecimal( char c ) const;
	[[nodiscard]] bool isAlphanum() const;
	[[nodiscard]] bool isAlphanum( char c ) const;
	[[nodiscard]] bool isSpace() const;
	[[nodiscard]] bool isSpace( char c ) const;
	[[nodiscard]] bool isNewline() const;
	[[nodiscard]] bool isNewline( char c ) const;

	// Getters
	[[nodiscard]] size_t length()				const {
		return this->sourceSize;
	}
	[[nodiscard]] std::string_view getSource() const noexcept {
		return this->source;
	}
	[[nodiscard]] std::string_view getSourcePath() const noexcept {
		return this->path;
	}
	[[nodiscard]] Location getLocation()		const {
		return this->at;
	}
	[[nodiscard]] int getCurrentLine()			const {
		return this->at.getLine();
	}
	[[nodiscard]] int getCurrentChar()			const {
		return this->at.getChar();
	}
	[[nodiscard]] int getCurrentIndex()			const {
		return this->at.getIndex();
	}

	// Static variables
	static constexpr char eof = '\0';
};

#endif
