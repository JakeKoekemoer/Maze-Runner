#include "Util/Console/Console.h"
#include <wtypes.h>
#include "Util/Window/Window.h"
#include "Util/ErrorHandle/ErrHandle.h";

int main() {
	Console::IncludeConsoleTimestamp();
	Console::WriteLine("Application Start");

	// Get the handle to our current application
	Console::WriteLine("Retrieving HInstance handle.");
	HINSTANCE hInstance = GetModuleHandle(NULL);
	Console::WriteLine("hInstance retrieved. Setting window handle.");

	Window::SetHInstance(hInstance);
	Console::WriteLine("Handle set successfully.");

	Console::WriteLine("Creating main window");
	int WindowHandle = Window::CreateMainWindow();

	if(WindowHandle == 0)
	{
		std::string LastErr = ErrHandle::GetLastErrorMessage();
		Console::WriteLine(LastErr);
		Console::WriteLine("Main window create FAILED.");
	}
	else
		Console::WriteLine("Main window created succeessfuly.");

	return 0;
}