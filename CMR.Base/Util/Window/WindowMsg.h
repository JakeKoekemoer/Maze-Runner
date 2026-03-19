#include <wtypes.h>

#pragma once

class WindowMsg {

	public:
		static LRESULT HandleWindowMessage(
			HWND windowHandle,
			UINT uMsg,
			WPARAM wParam,
			LPARAM lParam
		);
};