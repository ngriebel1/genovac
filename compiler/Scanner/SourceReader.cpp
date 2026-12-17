// Local dependencies
#include "..\Exceptions\ScannerException.h"
#include "Headers\SourceReader.h"

// Get the current character in the source
// string and advance the char pointer
char SourceReader::get() {
	// Bounds check
	if (!isAtEnd())
	{
		// Get and increment
		if (isNewline())
		{
			// Move to the next line
			at.setChar(1);
			at.incrementLine();
		}
		else
		{
			// Move to the next char
			at.incrementChar();
		}

		// Finally, get the character and advance the index
		char c = source.at(getCurrentIndex());
		at.incrementIndex();
		return c;
	}

	return eof;
}

// Check the current character in the source
// string without advancing the char pointer
char SourceReader::peek() const {
	return !isAtEnd()
		? source.at(getCurrentIndex())
		: eof;
}

// Get the previous character in the source string
char SourceReader::previous() const {
	// Make sure we're not at the
	// beginning of the source string
	if (getCurrentIndex() > 0) {
		return source.at(getCurrentIndex() - 1);
	}

	// Cannot get any more previous characters 
	throw ScannerException(
		"[Scanner]: No previous characters available", getSourcePath()
	);
}

// Get-less advance of the char pointer
void SourceReader::advance() {
	get();	// A single wasteful call to get() handles advance w/o return
}

// Determine if the char pointer is at the end
// of the source string
bool SourceReader::isAtEnd() const {
	return this->getCurrentIndex() >= this->sourceSize;
}

// Determine if peek() is an EOF char
bool SourceReader::isEOF() const {
	return (peek() == '\0');
}

// Determine if char c is an EOF char
bool SourceReader::isEOF(char c) const {
	return (c == '\0');
}

// Determine if SourceReader.peek() is 
// an alphabetical character
bool SourceReader::isAlpha() const {
	char c = peek();
	return (c >= 'a' && c <= 'z')
		|| (c >= 'A' && c <= 'Z');
}

// Determine if char c is an
// alphabetical character
bool SourceReader::isAlpha(char c) const {
	return (c >= 'a' && c <= 'z'
		|| (c >= 'A' && c <= 'Z'))
		|| (c == '_');
}

// Determine if peek() is a number
bool SourceReader::isNumber() const {
	const char c = peek();
	return (c >= '0' && c <= '9');
}

// Determine if char c is a number
bool SourceReader::isNumber(char c) const {
	return (c >= '0' && c <= '9');
}

bool SourceReader::isDecimal() const
{
	const char c = peek();
	return (c == '.');
}

bool SourceReader::isDecimal(char c) const
{
	return (c == '.');
}

// Determine if the current char is either an 
// alphabetical character or a number
bool SourceReader::isAlphanum() const {
	return (isAlpha() || isNumber() || peek() == '_');
}

// Determine if char c is either an 
// alphabetical character or a number
bool SourceReader::isAlphanum(char c) const {
	return (isAlpha(c) || isNumber(c) || c == '_');
}

// Determine if the current char is a space
bool SourceReader::isSpace() const {
	return isSpace( peek() );
}

// Determine if char c is a space
bool SourceReader::isSpace(char c) const {
	return (c == ' ' || c == '\t');
}

// Determine if the current char is a newline, '\n'
bool SourceReader::isNewline() const {
	return (peek() == '\n');
}

// Determine if char c is a newline
bool SourceReader::isNewline(char c) const {
	return (c == '\n');
}
