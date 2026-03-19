# Console Pipeline

## Overview

The console pipeline provides a simple wrapper around `std::cout` for writing diagnostic output during development. It supports optional timestamps on every line and accepts both string and integer values. It is made up of two classes: `Console` and `ErrHandle`.

---

## Classes

### `Console`

All members are static. You never instantiate this class - just call its methods directly anywhere in the codebase.

**Public Methods**

| Method | Description |
|---|---|
| `WriteLine(string)` | Writes a message to the console followed by a newline. |
| `WriteLine(int)` | Writes an integer to the console followed by a newline. |
| `Write(string)` | Writes a message with no trailing newline. |
| `Write(int)` | Writes an integer with no trailing newline. |
| `IncludeConsoleTimestamp()` | Turns timestamps on. Every subsequent `Write`/`WriteLine` call will be prefixed with the current date and time. |
| `ExcludeConsoleTimestamp()` | Turns timestamps off. |

**How Timestamps Work**

When timestamps are enabled, every `Write` call prefixes the output with the current local time in the format:

```
Wed Mar 19 10:45:23 2026 | Your message here
```

The timestamp is generated using `localtime_s` and `asctime_s` (Windows-safe versions of the standard C time functions).

---

### `ErrHandle`

A single utility class for retrieving the last Windows API error as a readable string.

| Method | Description |
|---|---|
| `GetLastErrorMessage()` | Calls `GetLastError()` and converts the error code to a human-readable string using `FormatMessageA`. Returns the error string, or the raw numeric code as a string if formatting fails. |

This is used in the window pipeline to report failures when `RegisterWindowStruct` or `CreateWindowEx` returns an error.

---

## Usage

```cpp
// Basic output
Console::WriteLine("DirectX setup complete.");

// With timestamps (call once at startup)
Console::IncludeConsoleTimestamp();
Console::WriteLine("Application Start.");

// Reporting a Windows API error
std::string err = ErrHandle::GetLastErrorMessage();
Console::WriteLine(err);
```

---

## Notes

- This is a **debug/development tool**. In a shipping game you would replace or disable this entirely.
- The console window is the standard Windows console attached to the process. It is visible because the project is built as a console application. If you later switch to a pure Win32 application (`WinMain` entry point with no console), `std::cout` will write nowhere and this class will silently do nothing.
- `Write` and `WriteLine` are overloaded for `string` and `int`. If you need to print a `float` or other type, convert it to a string first using `std::to_string()`.
