#pragma once
#include <windows.h>

class GameClock {
private:
    static LARGE_INTEGER frequency;
    static LARGE_INTEGER lastTime;
    static float deltaTime;

public:
    static void Start();
    static void Tick();
    static float GetDeltaTime();
};