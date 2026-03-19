#include "GameClock.h"

LARGE_INTEGER GameClock::frequency;
LARGE_INTEGER GameClock::lastTime;
float GameClock::deltaTime = 0.0f;

void GameClock::Start() {
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&lastTime);
}

void GameClock::Tick() {
    LARGE_INTEGER currentTime;
    QueryPerformanceCounter(&currentTime);

    deltaTime = (float)(currentTime.QuadPart - lastTime.QuadPart) / (float)frequency.QuadPart;

    lastTime = currentTime;
}

float GameClock::GetDeltaTime() {
    return deltaTime;
}