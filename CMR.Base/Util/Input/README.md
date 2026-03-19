# Input Handler

## Overview

`InputHandler` is a static utility class that tracks keyboard and mouse state across frames. It bridges the gap between raw Win32 messages and the clean per-frame query API that game scenes use. All members are static — you never instantiate this class.

---

## How It Works

Win32 delivers input events asynchronously through the window message queue. `InputHandler` receives those events, stores the raw state in internal arrays, and each frame produces a snapshot of "what changed this frame" versus "what was already held". This snapshot is what allows `IsKeyJustPressed()` to fire exactly once per keypress, rather than every frame while the key is down.

```
WndProc (WindowMsg.cpp)
    → InputHandler::ProcessMessage()     [stores raw key/mouse state]

MainLoop() — top of each iteration
    → InputHandler::BeginFrame()         [copies current→previous, clears delta state]

Scene::Update()
    → InputHandler::IsKeyJustPressed()   [compares current vs previous]
    → InputHandler::IsKeyHeld()
    → InputHandler::IsMouseJustClicked()
    → InputHandler::GetMousePos()
```

---

## Public API

| Method | Description |
|---|---|
| `BeginFrame()` | Must be called once per frame, before `SceneManager::Update()`. Snapshots the current key state into the previous state so "just pressed" detection works correctly. |
| `ProcessMessage(UINT msg, WPARAM wParam, LPARAM lParam)` | Routes a raw Win32 message into the input system. Called automatically from `WndProc` — you do not need to call this yourself. |
| `IsKeyJustPressed(int vkCode)` | Returns `true` only on the **single frame** a key transitions from up to down. |
| `IsKeyHeld(int vkCode)` | Returns `true` on every frame a key is held down, including the first frame. |
| `IsMouseJustClicked()` | Returns `true` only on the **single frame** the left mouse button was pressed. |
| `GetMousePos(int& outX, int& outY)` | Fills `outX` and `outY` with the current mouse position in client-area pixels (top-left origin). |

---

## Virtual Key Codes

Pass Windows virtual key codes (`VK_*`) to `IsKeyJustPressed` and `IsKeyHeld`. Common values:

| Key | Code |
|---|---|
| Arrow Up | `VK_UP` |
| Arrow Down | `VK_DOWN` |
| Arrow Left | `VK_LEFT` |
| Arrow Right | `VK_RIGHT` |
| Enter | `VK_RETURN` |
| Escape | `VK_ESCAPE` |
| Space | `VK_SPACE` |
| W / A / S / D | `'W'` / `'A'` / `'S'` / `'D'` |

A full list is available at: https://learn.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes

---

## Usage in a Scene

```cpp
void MainMenuScene::Update(float deltaTime) {
    // Navigate the menu with arrow keys
    if (InputHandler::IsKeyJustPressed(VK_DOWN)) {
        selectedIndex = (selectedIndex + 1) % totalItems;
    }
    if (InputHandler::IsKeyJustPressed(VK_UP)) {
        selectedIndex = (selectedIndex - 1 + totalItems) % totalItems;
    }

    // Confirm selection with Enter
    if (InputHandler::IsKeyJustPressed(VK_RETURN)) {
        ActivateSelectedItem();
    }

    // Mouse hover — check which button the cursor is over
    int mx, my;
    InputHandler::GetMousePos(mx, my);
    if (IsOverButton(mx, my, startButtonRect)) {
        selectedIndex = 0;
    }

    // Mouse click
    if (InputHandler::IsMouseJustClicked()) {
        ActivateSelectedItem();
    }
}
```

---

## Notes

- `BeginFrame()` is already called at the top of `MainLoop()` in `MazeMain.cpp`. You do not need to call it yourself from a scene.
- `ProcessMessage()` is already wired into `WindowMsg::HandleWindowMessage`. You do not need to call it yourself.
- Only left mouse button clicks are currently tracked (`WM_LBUTTONDOWN` / `WM_LBUTTONUP`). Right mouse button and scroll wheel are not yet handled.
- Key codes are raw virtual key codes (0–255). Codes outside this range are silently ignored.
