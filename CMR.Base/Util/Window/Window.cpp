#include "Window.h"
#include <windows.h>
#include <wtypes.h>
#include "../Console/Console.h"
#include "../ErrorHandle/ErrHandle.h"
#include "WindowMsg.h"

#pragma region Private Methods

std::string Window::Main_Window_ClassName = "Maze-Runner-Main-Window";
HINSTANCE Window::hInstance = NULL;
HWND Window::MainWindowHandle = NULL;

void Window::SetMainWindowClassName(std::string NewClassName) {
    Main_Window_ClassName = NewClassName;
}

std::string Window::GetMainWindowClassName() {
    return Main_Window_ClassName;
}

std::wstring Window::GetWideMainWindowClassName() {
    std::string WindowName = Window::GetMainWindowClassName();
    int WindowNameLen = WindowName.length();
    size_t newLength = ::MultiByteToWideChar(CP_UTF8, 0, WindowName.c_str(), WindowNameLen, 0, 0);
    
    if (newLength == 0) 
        return std::wstring();
    
    std::wstring result(newLength, 0);
    ::MultiByteToWideChar(CP_UTF8, 0, WindowName.c_str(), WindowNameLen, &result[0], newLength);
    return result;
}

#pragma endregion Private Methods

#pragma region Protected Methods

ATOM Window::RegisterWindowStruct() {

    tagWNDCLASSEXW wClass = {};

    wClass.cbSize = sizeof(wClass);
    wClass.style = CS_NOCLOSE;      // https://learn.microsoft.com/en-us/windows/win32/winmsg/window-class-styles
    
    wClass.lpfnWndProc = WindowMsg::HandleWindowMessage;

    wClass.cbClsExtra = 0;
    wClass.cbWndExtra = 0;
    wClass.hInstance = Window::GetHInstance();
    wClass.hIcon = NULL;
    wClass.hIconSm = NULL;

    std::wstring mainWindowCN = Window::GetWideMainWindowClassName();
    wClass.lpszClassName = mainWindowCN.c_str();

    // todo: Actually get a handle to a cursor resource for the window to use
    // wClass.hCursor = NULL;

    wClass.hbrBackground = NULL; // NULL meaning that we will paint our own background.
    wClass.lpszMenuName = NULL; // No menu at the top of the page. Should be a handle to a menu resource if one is added.

    return RegisterClassExW(&wClass);
}

#pragma region Protected Methods

#pragma region Public Methods

int Window::CreateMainWindow() {

    if (!RegisterWindowStruct()) {
        std::string LastErr = ErrHandle::GetLastErrorMessage();
        Console::WriteLine(LastErr);
        Console::WriteLine("Register Window Struct FAILED.");
        return 0;
    }

    HWND hwnd = CreateWindowEx(
        0,                                              // Optional window styles.
        Window::GetWideMainWindowClassName().c_str(),   // Window class
        L"Maze Runner Main Window",                     // Window text
        WS_OVERLAPPEDWINDOW,                            // Window style

        // Size and position
        0,                                              // x Pos on screen 
        0,                                              // y Pos on screen
        600,                                            // Height of the window
        600,                                            // Width of the window

        NULL,                                           // Parent window    
        NULL,                                           // Menu
        Window::GetHInstance(),                         // Instance handle
        NULL                                            // Additional application data
    );

    if (hwnd == NULL) {
        return 0;
    }

    ShowWindow(hwnd, SW_MAXIMIZE);
    SetMainWindowHandle(hwnd);

    return 1;
}

void Window::SetHInstance(HINSTANCE NewHInstance) {
    hInstance = NewHInstance;
}

HINSTANCE Window::GetHInstance() {
    return hInstance;
}

void Window::SetMainWindowHandle(HWND handle) {
    MainWindowHandle = handle;
}

HWND Window::GetMainWindowHandle() {
    return MainWindowHandle;
}

#pragma endregion Public Methods