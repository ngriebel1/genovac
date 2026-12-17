#include <vector>

#include "..\Scanner\Headers\Token.h"
#include "Headers\TokenStream.h"
#include "..\Exceptions\ParserException.h"

/// @brief Check if pointer is at the end of the token list
/// @return A boolean representing truth of pointer < tokenList.size()
/// @author Nicholas J. Griebel
bool TokenStream::isAtEnd()	const
{
	return peek().getType() == Token::TokenType::EOFSYMBOL;
}

/// @brief Check whether a provided token type is the same as the current type, and consume it if 
///		it is. <br>If it is not, throw a ParserException with the provided message<br>
/// @param TYPE The TokenType to check against
/// @param MESSAGE The message to use in a ParserException throw<br>
/// @throws ParserException upon non-matching condition<br>
/// @return A const reference to the matched token (contained in the TokenStream token list)
/// @author Nicholas J. Griebel
const Token& TokenStream::consume(const Token::TokenType &TYPE, const std::string &MESSAGE)
{
	if (peek().getType() == TYPE)
	{
		return get();
	}

	throw ParserException( MESSAGE, source, path, peek() );
}

/// @brief Check whether a provided token type is the same as the current type
/// @param TYPE The TokenType to check against
/// @return A boolean representing truth of peek() == TYPE
/// @author Nicholas J. Griebel
bool TokenStream::check(Token::TokenType TYPE) const
{
	return peek().getType() == TYPE;
}

/// @brief Returns the current token without advancing the stream position. <br>
/// @return <b>A constant reference to the token at the current stream pointer.</b>
/// @author Nicholas J. Griebel
const Token& TokenStream::peek() const
{
	return tokenList.at( pointer );
}

/// @brief Returns the current token from the stream and advances the internal position unless the token is EOF <br>
/// @throws ParserException If the token list is empty, or the last token in the list is not EOF<br>
/// @return	<b>A const reference to the current token in the token list.</b>
/// @author Nicholas J. Griebel
const Token& TokenStream::get()
{
	// Advance the location pointer if we're not an empty 
	// list and we're not at the end of the list already
	if (!tokenList.empty() && location() < tokenList.size())
	{
		const Token& returnRef = tokenList.at( pointer );

		if (returnRef.getType() != Token::TokenType::EOFSYMBOL)
		{
			++pointer;
		}

		return returnRef;
	}

	// Throw an exception for an empty list
	if (tokenList.empty())
	{
		throw ParserException( "Empty token list received by parser", path );
	}

	// Throw an exception for a missing EOF token
	throw ParserException( "Missing EOF token in token list", path );
}

/// @brief Advance internal position of the token stream without returning a value
/// @author Nicholas J. Griebel
void TokenStream::advance()
{
	// Position is advanced using a wasteful call to get()
	get(); 
}

/// @brief Returns the token immediately before the current stream position.<br>
/// @throws ParserException If the stream is at its beginning position.<br>
/// @return <b>A constant reference to the previous token.</b>
const Token& TokenStream::previous() const
{
	if (location() > 0)
	{
		return tokenList.at( pointer - 1 );
	}

	throw ParserException( "No more previous tokens to return", path );
}

/// @brief Returns the size of the current token list<br>
/// @return <b>A size type representing the size of the current token list
std::vector<Token>::size_type TokenStream::location() const
{
	return pointer;
}
