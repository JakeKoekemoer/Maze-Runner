#include <string>;
#include "ErrHandle.h";
#include <wtypes.h>

#pragma region Public Methods

std::string ErrHandle::GetLastErrorMessage() {
    DWORD error = GetLastError();

    LPSTR messageBuffer = nullptr;
    size_t size = FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL,
        error,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPSTR)&messageBuffer,
        0,
        NULL
    );

    if (size > 0) {
        std::string Result = std::string(messageBuffer);
        LocalFree(messageBuffer);

        return Result;
    }
    else {
        return std::to_string(error);
    }
}

#pragma endregion Public Methods