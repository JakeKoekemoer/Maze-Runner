#include <string>
#include <wtypes.h>

#pragma once

class Window {

	private:
		static HINSTANCE hInstance;
		static HWND MainWindowHandle;
		static std::string Main_Window_ClassName;

		static void SetMainWindowClassName(std::string NewClassName);
		static std::string GetMainWindowClassName();
		static std::wstring GetWideMainWindowClassName();

	protected:
		static ATOM RegisterWindowStruct();

	public :
		static int CreateMainWindow();

		static void SetHInstance(HINSTANCE NewHInstance);
		static HINSTANCE GetHInstance();

		static void SetMainWindowHandle(HWND handle);
		static HWND GetMainWindowHandle();
};