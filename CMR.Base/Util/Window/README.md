# Window Pipeline

## Overview

The window pipeline is responsible for creating and managing the Win32 application window. It is split across two classes: `Window` and `WindowMsg`.

---

## Classes

### `Window`

Handles window registration and creation. All members are static - there is only ever one main window.

| Member | Type | Description |
|---|---|---|
| `hInstance` | `HINSTANCE` | Handle to this running instance of the application. Must be set before creating a window. |
| `MainWindowHandle` | `HWND` | Handle to the created window. Used by DirectX to attach the swap chain. |
| `Main_Window_ClassName` | `std::string` | The internal name Windows uses to identify this window class. Defaults to `"Maze-Runner-Main-Window"`. |

**Public Methods**

| Method | Description |
|---|---|
| `SetHInstance(HINSTANCE)` | Must be called before `CreateMainWindow()`. Pass the result of `GetModuleHandle(NULL)`. |
| `GetHInstance()` | Returns the stored instance handle. |
| `CreateMainWindow()` | Registers the window class and creates the window. Returns `1` on success, `0` on failure. |
| `SetMainWindowHandle(HWND)` | Stores the window handle after creation. Called internally by `CreateMainWindow()`. |
| `GetMainWindowHandle()` | Returns the window handle. Used by `DirectX::SetupSwapChain()` to bind the swap chain to this window. |

---

### `WindowMsg`

Handles the Win32 message callback. Windows calls `HandleWindowMessage` whenever something happens to the window (resize, click, close, etc).

| Method | Description |
|---|---|
| `HandleWindowMessage(...)` | The window procedure. Forwards every incoming message to `InputHandler::ProcessMessage()` first so the input system sees all events. Then handles `WM_DESTROY` by posting a quit message, which causes `MainLoop()` to exit. All other messages are forwarded to `DefWindowProc` for default handling. |

---

## Startup Sequence

The window must be created before DirectX is initialised because the swap chain needs a valid `HWND` to bind to.

```
GetModuleHandle(NULL)
    → Window::SetHInstance()
    → Window::CreateMainWindow()
        → RegisterWindowStruct()       // registers the window class with Windows
            → RegisterClassExW()
        → CreateWindowEx()             // creates the actual OS window
        → ShowWindow()                 // makes it visible
        → SetMainWindowHandle()        // stores the HWND for DirectX to use later
```

---

## Message Loop

The message loop lives in `MainLoop()` in `MazeMain.cpp`. It uses `PeekMessage` rather than `GetMessage` so the loop never blocks - it processes any pending Windows messages and immediately continues to the game update and render.

```cpp
while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
    if (msg.message == WM_QUIT)
        running = false;
    TranslateMessage(&msg);
    DispatchMessage(&msg);   // routes message to HandleWindowMessage
}
```

When the user closes the window, `WM_DESTROY` is received, `PostQuitMessage(0)` is called, `WM_QUIT` appears in the message queue, `running` is set to false, and the loop exits cleanly.

---

## Adding New Window Messages

Standard keyboard and mouse input is handled automatically by `InputHandler` — you do not need to add message cases for `WM_KEYDOWN`, `WM_KEYUP`, `WM_MOUSEMOVE`, or `WM_LBUTTONDOWN`. See `Util/Input/README.md` for the full input API.

For other Win32 events not covered by `InputHandler` (e.g. `WM_SIZE` for window resize, `WM_SETFOCUS`), add a new `case` inside `WindowMsg::HandleWindowMessage`:

```cpp
case WM_SIZE:
    // handle window resize
    return 0;
```

A full list of Windows message codes is available at:
https://learn.microsoft.com/en-us/windows/win32/winmsg/about-messages-and-message-queues
