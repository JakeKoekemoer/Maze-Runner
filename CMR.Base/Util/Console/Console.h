#pragma once

#include <string>

class Console {

	private:
		static bool IncludeTimestamp;

		static void WriteNewLine();
		static void WriteTimestamp();
		static bool ShouldTimestamp();

	public:

		static void Write(const std::string& message);
		static void Write(int value);

		static void WriteLine(const std::string& message);
		static void WriteLine(int value);

		static void IncludeConsoleTimestamp();
		static void ExcludeConsoleTimestamp();
};