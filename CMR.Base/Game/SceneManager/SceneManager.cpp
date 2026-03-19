#include "SceneManager.h"
#include "../../Util/Scene/BaseScene.h"

#pragma region Private Fields

Scene* SceneManager::currentScene = nullptr;

#pragma endregion Private Fields

#pragma region Public Methods

void SceneManager::SetScene(Scene* newScene) {
    if (currentScene != nullptr) {
        currentScene->OnExit();
        delete currentScene;
    }

    currentScene = newScene;

    if (currentScene != nullptr) {
        currentScene->OnEnter();
    }
}

void SceneManager::Update(float deltaTime) {
    if (currentScene != nullptr)
        currentScene->Update(deltaTime);
}

void SceneManager::Render() {
    if (currentScene != nullptr)
        currentScene->Render();
}

#pragma endregion Public Methods