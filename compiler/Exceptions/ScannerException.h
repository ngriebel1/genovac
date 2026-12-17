#ifndef SCANNEREXCEPTION_H_
#define SCANNEREXCEPTION_H_

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "DiagnosticFormatter.h"
#include "../Scanner/Headers/SourceReader.h"

class ScannerException : public std::runtime_error
{
	std::optional<Location> where;
	std::string path;

public:
	explicit ScannerException( const std::string_view message, const std::string_view sourcePath = {} )
		: std::runtime_error( std::string( message ) ), path( sourcePath )
	{}

	explicit ScannerException(
		const std::string_view message,
		const SourceReader& reader,
		const Location& location )
		: std::runtime_error( DiagnosticFormatter::formatScanner( message, reader.getSource(), location ) ),
		where( location ), path( reader.getSourcePath() )
	{}

	[[nodiscard]] const std::string& getSourcePath() const noexcept { return path; }

	[[nodiscard]] const std::optional<Location>& getLocation() const noexcept
	{
		return where;
	}
};

#endif
