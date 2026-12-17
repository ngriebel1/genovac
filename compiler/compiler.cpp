// Standard Library dependencies
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <iterator>
#include <chrono>
#include <format>

// Local dependencies
#include "Exceptions/DiagnosticFormatter.h"
#include "Parser/Headers/Expr.h"
#include "Scanner/Headers/Token.h"
#include "Parser/Headers/Parser.h"
#include "Scanner/Headers/Scanner.h"
#include "Semantics/Headers/SemanticAnalyzer.h"

/*	Return Code Map
 *
 *	 0:		Successful compilation, no exceptions
 *	-1:		Missing source file path (no arguments in genovac call)
 *	-2:		Unable to open referenced source file path
 *	-3:		Exceptions encountered during scanning
 *	-4:		Exceptions encountered during parsing
 *	-5:		Exceptions encountered during analysis
 *	-6:		Exceptions encountered during typecheck
 *	
 * CLI Argument Map
 * 
 *		--projenv (-p): Set a project environment path - the compiler will look here for named source files
 *	
 */	

//
// KNOWN ERRORS @ GLOBAL TODOs:
// 
//

// Some colors for use in the CLI
// Note: (ANSI - Portable)
constexpr const char* green = "\033[38;2;90;200;120m";
constexpr const char* red = "\033[38;2;220;90;90m";
constexpr const char* reset = "\033[0m";
// Colored exception prefix
const std::string exceptionPrefix = std::string("[") + red + "Exception" + std::string( reset ) + "]: ";

namespace {
	int compilerEntryPoint( const std::vector<std::string>& arguments )
	{
		std::vector<std::string> paths = { };
		std::string projectPath;
		
		// Get our project path if there is one
		for (std::vector<std::string>::size_type x = 0; x < arguments.size(); x++)
		{
			if (arguments[x] == "--projenv" || arguments[x] == "-p")
			{
				if (x + 1 < arguments.size())
				{
					projectPath = arguments[x + 1];
				}
			}
		}

		// Get all of our source string paths
		for (const auto& str : arguments)
		{
			// transform the string to lower case
			std::string lower = str;
			std::ranges::transform( lower, lower.begin(),
				[] ( const unsigned char ch )
				{
					return static_cast<char>(std::tolower( ch ));
				} );

			// gather all source file paths
			if (lower.ends_with( ".gnv" ))
			{
				paths.push_back( str );
			}
		}

		// Compile all source files
		for (const auto& path : paths)
		{
			std::ifstream file;

			// Was a project path provided?
			if (!projectPath.empty())
			{
				std::string environmentPath = projectPath;

				// Check if the provided project path is terminated with a slash or not.
				// If it's not, add it
				if (environmentPath.ends_with("/") || environmentPath.ends_with("\\"))
				{
					environmentPath.append( path );
				}
				else
				{
					// Missing trailing slash -- add it
					// (compatible with both linux & windows)
					environmentPath.append( "/" );
					environmentPath.append( path );
				}

				file = std::ifstream(environmentPath);
			}
			else
			{
				file = std::ifstream( path );
			}

			// Make sure the source file opened okay
			if (!file)
			{
				std::cerr << DiagnosticFormatter::errorPrefix( path ) << "Could not open file\n";
				return -2;
			}

			std::string source(
				(std::istreambuf_iterator( file )),
				std::istreambuf_iterator<char>()
			);

			// Begin the compilation timer here
			const auto start = std::chrono::steady_clock::now();

			Scanner scanner = Scanner( source, path );
			const std::vector<Token> tokens = scanner.scan();

			if (!scanner.hadExceptions())
			{
				Parser parser = Parser( tokens, source, path );
				std::vector<StmtPtr> statements = parser.parse();

				// Parser had exceptions?
				// PS: Would it hurt you to smile?
				if (!parser.hadExceptions())
				{
					// If not, start next stage (semantic analysis)
					SemanticAnalyzer analyzer = SemanticAnalyzer( statements, source, path );
					analyzer.analyze();

					// Analyzer had exceptions?
					if (!analyzer.hadExceptions())
					{
						const auto end = std::chrono::steady_clock::now();
						const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

						// Get the current time
						const auto now = std::chrono::floor<std::chrono::seconds>(
							std::chrono::system_clock::now()
						);
						const auto localNow = std::chrono::current_zone()->to_local( now );

						// If not, display compilation success message
						std::cout << std::format( "\n[{:%m-%d-%Y @%H:%M:%S}]: ", localNow )
							<< green << "Compilation success"
							<< reset << " - "
							<< elapsed.count()
							<< "ms elapsed\n";

						return 0;
					}

					// Semantic analysis had exceptions.
					std::cerr << "\n[" << red << "Compilation halted!" << reset << "]: ";
					std::cerr << "Exceptions encountered during semantic analysis\n";
					return -5;
				}

				// Parser had exceptions
				std::cerr << "\n[" << red << "Compilation halted!" << reset << "]: ";
				std::cerr << "Exceptions encountered during parsing\n";
				return -4;
			}

			// Scanner had exceptions
			std::cerr << "\n[" << red << "Compilation halted!" << reset << "]: ";
			std::cerr << "Exceptions encountered during lexing\n";
			return -3;
		}

		return -1;
	}
}

// Small main stub that converts C-style arguments into 
// a proper C++ vector and passes it to the compiler entry point
int main(const int argc, char* argv[])
{
	if (argc > 1)
	{
		std::vector<std::string> arguments;

		for (int x = 1; x < argc; x++)
		{
			arguments.emplace_back( argv[x] );
		}

		return compilerEntryPoint( arguments );
	}

	std::cerr << exceptionPrefix << "Missing source path\n";
	std::cerr << "Usage: genovac [source_path]\n";
	return -1;
}
