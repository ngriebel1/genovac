#ifndef LOCATION_H_
#define LOCATION_H_

/// <summary>
///		Serves a dual purpose, providing both a way to represent the location of 
///		  a token, and a way to keep track of the source string in a SourceReader
/// </summary>
/// 
/// <remarks>
///		<author> Nicholas J. Griebel </author>
/// </remarks>
struct Location
{
private:
	int _line;
	int _char;
	int _index;
	size_t _length;

public:
	// Include linenum and charnum
	explicit Location(const int LINE = 0, const int CHAR = 0, int INDEX = 0, size_t LENGTH = 0)
		: _line(LINE), _char(CHAR), _index(INDEX), _length(LENGTH) {}

	// ***************** GETTERS ***************** //
	[[nodiscard]] int getLine() const { return this->_line; }
	[[nodiscard]] int getChar() const { return this->_char; }
	[[nodiscard]] int getIndex() const { return this->_index; }
	[[nodiscard]] size_t getLength() const { return this->_length; }

	// ***************** SETTERS ***************** //
		// Index setters
	void incrementIndex() { ++_index; }
	void setIndex(int INDEX) { this->_index = INDEX; }
	// Line setters
	void incrementLine() { ++_line; }
	void setLine(int LINE) { this->_line = LINE; }
	// Char setters
	void incrementChar() { ++_char; }
	void setChar(int CHAR) { this->_char = CHAR; }

	void setLength(size_t LENGTH) { this->_length = LENGTH; }
};

#endif