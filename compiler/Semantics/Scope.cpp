// Standard Library dependencies
#include <algorithm>
#include <string_view>
#include <cstdint>
#include <string>
#include <utility>
#include <type_traits>
#include <vector>

// Local dependencies
#include "Headers/Scope.h"
#include "../Scanner/Headers/Token.h"
#include "../Parser/Headers/Stmt.h"

namespace
{
	constexpr std::uint64_t FnvOffsetBasis = 14695981039346656037ull;
	constexpr std::uint64_t FnvPrime = 1099511628211ull;

	/// @brief Mixes one byte into the running FNV-1a hash.
	/// @param hash The hash value to update.
	/// @param byte The byte to incorporate.
	void hashByte(std::uint64_t& hash, const unsigned char byte)
	{
		hash ^= byte;
		hash *= FnvPrime;
	}

	/// @brief Adds the eight bytes of a 64-bit integer to the running hash in little-endian order.
	/// @param hash The hash value to update.
	/// @param value The integer value to hash.
	void hashU64(std::uint64_t& hash, const std::uint64_t value)
	{
		for (unsigned int shift = 0; shift < 64; shift += 8)
			hashByte(hash, static_cast<unsigned char>(value >> shift));
	}

	/// @brief Adds a string's length and bytes to the running hash.
	/// @param hash The hash value to update.
	/// @param value The string whose contents will be hashed.
	void hashString(std::uint64_t& hash, const std::string_view value)
	{
		hashU64(hash, static_cast<std::uint64_t>(value.size()));
		for (unsigned char byte : value)
			hashByte(hash, byte);
	}

	/// @brief Adds a type's base token, pointer depth, and modifiers to the running hash.
	/// @param hash The hash value to update.
	/// @param type The type metadata to hash.
	void hashType(std::uint64_t& hash, const Type& type)
	{
		using TokenValue = std::underlying_type_t<Token::TokenType>;
		const auto tokenType = static_cast<TokenValue>(type.type.getType());

		hashU64(hash, static_cast<std::uint64_t>(tokenType));
		hashU64(hash, static_cast<std::uint64_t>(type.ptrDepth));
		hashU64(hash, static_cast<std::uint64_t>(type.modifiers.size()));

		std::vector<Token::TokenType> sortedModifiers;
		for (const Token& modifier : type.modifiers)
			sortedModifiers.push_back(modifier.getType());

		std::ranges::sort(sortedModifiers);
		for (const Token::TokenType modifier : sortedModifiers)
		{
			const auto modifierValue = static_cast<TokenValue>(modifier);
			hashU64(hash, static_cast<std::uint64_t>(modifierValue));
		}
	}
}

/// @brief Computes a 64-bit hash for a function signature using the function name, parameter count, and parameter types.
/// @param function The function metadata to hash, including its name and parameter list.
/// @return A 64-bit hash value representing the function signature.
std::uint64_t hashFunctionSignature(const Function& function)
{
	std::uint64_t hash = FnvOffsetBasis;
	hashString(hash, function.name);
	hashU64(hash, static_cast<std::uint64_t>(function.parameters.size()));

	for (const Variable& parameter : function.parameters)
		hashType(hash, parameter.type);

	return hash;
}

/// @brief Adds a variable to this scope if its name is not already declared here.
/// @param VARIABLE The variable to move into the scope on successful insertion.
/// @return `true` if the variable was added; `false` if this scope already contains that name.
bool Scope::declare( Variable&& VARIABLE )
{
	return variables.try_emplace( VARIABLE.name, std::move( VARIABLE ) ).second;
}

/// @brief Adds a function to this scope if its name is not already declared here
/// @param FUNCTION The function to move into the scope on successful insertion
/// @return `true` if the variable was added; `false` if this scope already contains that name.
bool Scope::declare( Function&& FUNCTION )
{
	// Get the overload vector for FUNCTION.name
	auto& overloads = functions[FUNCTION.name];

	// Set FUNCTION's signature hash
	FUNCTION.signatureHash = hashFunctionSignature( FUNCTION );

	// Check against each overload
	for (const Function& existing : overloads)
	{
		// Compare the functions
		if (existing == FUNCTION)
		{
			// They match. Return false (cannot declare)
			return false;
		}
	}

	// The function does not exist. Add it to an overload list (can declare)
	overloads.push_back( std::move( FUNCTION ) );
	return true;
}

/// @brief Finds a variable declared in this scope only.<br>
/// @param name The identifier to find.<br>
/// @return A pointer to the variable, or `nullptr` if it is not declared in this scope.
const Variable* Scope::variableLookupLocal( const std::string& name ) const
{
	const auto it = variables.find( name );
	return it != variables.end() ? &it->second : nullptr;
}

/// @brief Looks up a variable by name in the current scope, then recursively in parent scopes.<br>
/// @param name The identifier to search for.<br>
/// @return A pointer to the matching <b>Variable</b> if found; otherwise <b>nullptr</b>.
const Variable* Scope::variableLookup( const std::string& name ) const
{
	// If we find the variable, return a pointer to it
	if (const Variable* variable = variableLookupLocal(name))
	{
		return variable;
	}

	// return nullptr if we reach the end,
	// or recurse into the parent and check it
	return parent != nullptr
		? parent->variableLookup( name )
		: nullptr;
}

/// @brief Finds a function declared in this scope only.<br>
/// @param name The function's identifier<br>
/// @return A pointer to the function overload list, or `nullptr` if it is not declared in this scope.
const std::vector<Function>* Scope::functionLookupLocal( const std::string& name) const
{
	// TODO: Instead of returning the overload list, 
	//		 look through the list and return the proper
	//		 overloaded function 
	const auto it = functions.find( name );
	// We cannot return a single function because this is going to be an overload list
	return it != functions.end() ? &it->second : nullptr;
}

/// @brief Looks up a function by name in the current scope, then recursively in parent scopes.<br>
/// @param name The function's identifier<br>
/// @return A pointer to the matching function overload list if found; otherwise <b>nullptr</b>.
const std::vector<Function>* Scope::functionLookup( const std::string& name) const
{
	// If we find the function, return a pointer to it
	if (const std::vector<Function>* function = functionLookupLocal(name))
	{
		return function;
	}

	// Return nullptr if we reach the end
	// or recurse into the parent and check it
	return parent != nullptr
		? parent->functionLookup( name )
		: nullptr;
}