#include "WindowMsg.h";
#include <wtypes.h>;
#include "../Input/InputHandler.h"

#pragma region Public Methods

LRESULT WindowMsg::HandleWindowMessage(
	HWND windowHandle,
	UINT uMsg,
	WPARAM wParam,
	LPARAM lParam
) {
    InputHandler::ProcessMessage(uMsg, wParam, lParam);

    switch (uMsg)
    {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProc(windowHandle, uMsg, wParam, lParam);
}

#pragma endregion Public Methods