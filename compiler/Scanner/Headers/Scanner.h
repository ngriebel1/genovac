#ifndef SCANNER_H_
#define SCANNER_H_

// Library dependencies
#include <string>
#include <string_view>
#include <vector>

// Local dependencies (sibling-relative includes preserved after relocation)
#include "Location.h"
#include "SourceReader.h"
#include "Token.h"

class Scanner
{
	// ----- PRIVATE ATTRIBS ----- //
	SourceReader reader;
	std::vector<Token> tokenList;
	bool exception;
	bool hasBeenScanned;

	// ----- PRIVATE METHODS ----- //
	[[nodiscard]] char scanChar();
	[[nodiscard]] std::string scanString();
	[[nodiscard]] double scanNumber( const Location& start );

public:
	[[nodiscard]] std::vector<Token> scanLine();

	// CONSTRUCTOR
	explicit Scanner( const std::string_view SOURCE, const std::string_view PATH = {} )
		: reader( SOURCE, PATH ),
		exception( false ),
		hasBeenScanned( false )
	{
		// Set up a memory pool for tokenList based on 
		// the assumption of 1 token every 4 bytes to avoid
		// constant copy/realloc operations taking place on
		// tokenList
		tokenList.reserve( reader.length() / 4 );
	}

	// ENTRY POINT
	[[nodiscard]] std::vector<Token> scan();

	// PUBLIC METHODS
	[[nodiscard]] bool hadExceptions() const
	{
		return exception;
	}

	[[nodiscard]] bool alreadyScanned() const
	{
		return hasBeenScanned;
	}
};

#endif