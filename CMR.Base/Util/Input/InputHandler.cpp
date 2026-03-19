#include "InputHandler.h"
#include <cstring>

#pragma region Static Field Definitions

bool InputHandler::currentKeys[KEY_COUNT]  = {};
bool InputHandler::previousKeys[KEY_COUNT] = {};

bool InputHandler::mouseDown     = false;
bool InputHandler::mousePrevDown = false;

int  InputHandler::mouseX = 0;
int  InputHandler::mouseY = 0;

#pragma endregion Static Field Definitions

#pragma region Public Methods

void InputHandler::BeginFrame() {
    memcpy(previousKeys, currentKeys, sizeof(currentKeys));
    mousePrevDown = mouseDown;
}

void InputHandler::ProcessMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_KEYDOWN:
            if (wParam < KEY_COUNT)
                currentKeys[wParam] = true;
            break;

        case WM_KEYUP:
            if (wParam < KEY_COUNT)
                currentKeys[wParam] = false;
            break;

        case WM_LBUTTONDOWN:
            mouseDown = true;
            mouseX = (int)(short)LOWORD(lParam);
            mouseY = (int)(short)HIWORD(lParam);
            break;

        case WM_LBUTTONUP:
            mouseDown = false;
            mouseX = (int)(short)LOWORD(lParam);
            mouseY = (int)(short)HIWORD(lParam);
            break;

        case WM_MOUSEMOVE:
            mouseX = (int)(short)LOWORD(lParam);
            mouseY = (int)(short)HIWORD(lParam);
            break;
    }
}

bool InputHandler::IsKeyJustPressed(int vkCode) {
    if (vkCode < 0 || vkCode >= KEY_COUNT) return false;
    return currentKeys[vkCode] && !previousKeys[vkCode];
}

bool InputHandler::IsKeyHeld(int vkCode) {
    if (vkCode < 0 || vkCode >= KEY_COUNT) return false;
    return currentKeys[vkCode];
}

bool InputHandler::IsMouseJustClicked() {
    return mouseDown && !mousePrevDown;
}

void InputHandler::GetMousePos(int& outX, int& outY) {
    outX = mouseX;
    outY = mouseY;
}

#pragma endregion Public Methods
