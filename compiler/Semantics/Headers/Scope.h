#ifndef SCOPE_H_
#define SCOPE_H_

// Standard Library dependencies
#include <unordered_map>
#include <vector>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <string>

// Local dependencies
#include "../../Scanner/Headers/Location.h"
#include "../../Scanner/Headers/Token.h"
#include "../../Parser/Headers/Expr.h"

struct Type
{
	std::vector<Token> modifiers;
	Token type;
	std::size_t ptrDepth = 0;

	public:
		bool operator==(const Type& other) const
		{
			// types match and ptrDepths match?
			bool typesMatch = type.getType() == other.type.getType();
			bool ptrDepthsMatch = ptrDepth == other.ptrDepth;
			
			if (modifiers.size() != other.modifiers.size())
			{
				return false;
			}

			
			// Sort both modifier lists so modifier order does not matter
			// E.G a function with int x(const static int x) should not be
			// different than int x(static const int x)
			std::vector<Token::TokenType> leftModifiers;
			std::vector<Token::TokenType> rightModifiers;

			for (const Token& modifier : modifiers)
			{
				leftModifiers.push_back( modifier.getType() );
			}

			for (const Token& modifier : other.modifiers)
			{
				rightModifiers.push_back( modifier.getType() );
			}

			std::ranges::sort( leftModifiers );
			std::ranges::sort( rightModifiers );

			return typesMatch && ptrDepthsMatch && (leftModifiers == rightModifiers);
		}
};

struct Variable
{
	Type type;
	std::string name;
	Location location;
	ExprPtr value;	// Default value literal
};

struct Function
{
	Type returnType;					// Function return type
	std::string name;					// Function name
	std::vector<Variable> parameters;	// Function parameters
	std::uint64_t signatureHash = 0;	// Function's hash identifier

	bool operator==(const Function& other) const
	{
		if (parameters.size() == other.parameters.size())
		{
			// Signature hash matches other's signature hash?
			// Check for a potential collision
			if (signatureHash == other.signatureHash)
			{
				if (name == other.name)
				{
					for (std::vector<Variable>::size_type x = 0; x < parameters.size(); x++)
					{
						if (parameters[x].type != other.parameters[x].type)
						{
							// Found a non-matching type
							return false;
						}
					}

					return true;
				}
			}
		}

		return false;
	}
};

[[nodiscard]] std::uint64_t hashFunctionSignature(const Function& function);

class Scope
{
	Scope* parent = nullptr;
	Type returnType;

	// Variable & Function maps
	std::unordered_map<std::string, Variable> variables;
	std::unordered_map<std::string, std::vector<Function>> functions;
	
	public:
		explicit Scope(Scope* PARENT = nullptr, const Type &RETURNTYPE=Type{
			.modifiers={},
			.type=Token(Token::TokenType::VOID,"",Location(0,0,0),std::monostate{}),
			.ptrDepth=0
		}) : parent(PARENT), returnType(RETURNTYPE) {}

		// VARIABLE CONTROL
		bool declare(Variable&& VARIABLE);
		const Variable* variableLookupLocal( const std::string& name ) const;
		const Variable* variableLookup( const std::string& name ) const;

		// FUNCTION CONTROL
		bool declare( Function&& FUNCTION );
		const std::vector<Function>* functionLookupLocal( const std::string& name ) const;
		const std::vector<Function>* functionLookup( const std::string& name ) const;
};

#endif
