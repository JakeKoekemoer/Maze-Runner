#include "../../Util/Scene/BaseScene.h"

#pragma once

class SceneManager {
private:
    static Scene* currentScene;

public:
    static void SetScene(Scene* newScene);
    static void Update(float deltaTime);
    static void Render();
};