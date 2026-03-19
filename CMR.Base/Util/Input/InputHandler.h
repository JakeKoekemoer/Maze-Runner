#pragma once
#include <wtypes.h>

// InputHandler tracks keyboard and mouse state across frames.
// Call BeginFrame() once at the start of each game loop iteration.
// Route Win32 messages through ProcessMessage() from WndProc.
class InputHandler {
public:
    // Called once per frame before Update(); snapshots current -> previous state.
    static void BeginFrame();

    // Called from WndProc to feed raw Win32 input messages in.
    static void ProcessMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    // Returns true only on the frame the key transitioned from up to down.
    static bool IsKeyJustPressed(int vkCode);

    // Returns true while the key is held down.
    static bool IsKeyHeld(int vkCode);

    // Returns true only on the frame the left mouse button was clicked.
    static bool IsMouseJustClicked();

    // Returns the current mouse position in client-area pixels.
    static void GetMousePos(int& outX, int& outY);

private:
    static constexpr int KEY_COUNT = 256;

    static bool currentKeys[KEY_COUNT];
    static bool previousKeys[KEY_COUNT];

    static bool mouseDown;
    static bool mousePrevDown;

    static int mouseX;
    static int mouseY;
};
