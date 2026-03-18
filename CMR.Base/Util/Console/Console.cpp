#include "Console.h"
#include <iostream>
#include <iomanip>
#include <ctime>
#include <stdlib.h>

#pragma region Private Methods

/// <summary>
/// This flag controls if timestamps are written to the console or not
/// </summary>
bool Console::IncludeTimestamp = false;

/// <summary>
/// Write a new line to the console
/// </summary>
void Console::WriteNewLine() {
	std::cout << std::endl;
}

/// <summary>
/// Write the timestamp to the console followed by the "|" character
/// </summary>
void Console::WriteTimestamp() {
	time_t timeT = time(NULL); // Number of seconds since 1 Jan 1970
	struct tm tmpTimeBuffer; // Buffer to write the time into
	char prettyDate[26];

	localtime_s(&tmpTimeBuffer, &timeT); // Copy the data from timeT to the buffer
	asctime_s(prettyDate, sizeof prettyDate, &tmpTimeBuffer); // Format the date from the buffer.

	if (prettyDate[24] == '\n') prettyDate[24] = '\0'; // asctime_s always terminates return with \n

	// NB: DO NOT USE WRITE HERE AGAIN, YOU WILL CALL THIS FUNCTION RECURSIVELY TO NO END
	std::cout << prettyDate;
	std::cout << " | ";
}

#pragma region Private Methods

#pragma region Public Methods

/// <summary>
/// Should we be writing the timestamp to the console or not?
/// </summary>
/// <returns></returns>
bool Console::ShouldTimestamp() {
	return IncludeTimestamp;
}

/// <summary>
/// Write a single message line to the console
/// </summary>
/// <param name="message">The message to display</param>
void Console::WriteLine(const std::string &message) {
	Console::Write(message);
	Console::WriteNewLine();
}

/// <summary>
/// Write a single integer value to the console
/// </summary>
/// <param name="value">The value to display</param>
void Console::WriteLine(int value) {
	Console::Write(value);
	WriteNewLine();
}

/// <summary>
/// Write a line to the console with no terminated new line at the end
/// </summary>
/// <param name="message">The message to display</param>
void Console::Write(const std::string &message) {
	if (ShouldTimestamp) WriteTimestamp();
	std::cout << message;
}

/// <summary>
///  Write an integer out to the console
/// </summary>
/// <param name="value">The value to display</param>
void Console::Write(int value) {
	if (ShouldTimestamp) WriteTimestamp();
	std::cout << value;
}

/// <summary>
/// Toggle on the flag for including timestamps in the Write / WriteLine methods
/// </summary>
void Console::IncludeConsoleTimestamp() {
	IncludeTimestamp = true;
}

/// <summary>
/// Toggle to turn off the flag for including timestamps in the Write / WriteLine methods
/// </summary>
void Console::ExcludeConsoleTimestamp() {
	IncludeTimestamp = false;
}

#pragma region Public Methods