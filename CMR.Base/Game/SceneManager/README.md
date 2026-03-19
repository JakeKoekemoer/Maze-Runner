# Scene System

## Overview

The scene system manages what is currently active in the game. Everything that can be displayed or updated - a level, a main menu, a cutscene, a loading screen, a game over screen - is a scene. The engine does not know or care what kind of scene is active. It simply calls `Update()` and `Render()` on whatever scene the `SceneManager` is currently holding.

---

## Classes

### `Scene` (BaseScene.h)

The abstract base class. Every scene in the game inherits from this. It defines the four things every scene must be able to do.

```cpp
class Scene {
public:
    virtual ~Scene() = default;
    virtual void OnEnter() = 0;
    virtual void OnExit() = 0;
    virtual void Update(float deltaTime) = 0;
    virtual void Render() = 0;
};
```

| Method | When it is called | What to put in it |
|---|---|---|
| `OnEnter()` | Once, when the scene becomes active | Load textures, meshes, audio. Set initial state. |
| `OnExit()` | Once, when the scene is being replaced | Release resources. Stop audio. Save state if needed. |
| `Update(float deltaTime)` | Every frame, before rendering | Move objects, check collisions, read input, run timers. |
| `Render()` | Every frame, during the render pass | Record draw calls into the DirectX command list. |

`deltaTime` is the time in seconds since the last frame (e.g. `0.016` at 60fps). Multiply all movement and timers by it so the game runs at the same speed regardless of frame rate.

---

### `SceneManager`

Owns the currently active scene and routes `Update` and `Render` calls to it. Also handles the transition between scenes.

| Method | Description |
|---|---|
| `SetScene(Scene* newScene)` | Transitions to a new scene. Calls `OnExit()` on the old one, deletes it, then calls `OnEnter()` on the new one. |
| `Update(float deltaTime)` | Forwards to `currentScene->Update()`. Called every frame from `MainLoop()`. |
| `Render()` | Forwards to `currentScene->Render()`. Called every frame from `DirectX::RenderFrame()`. |

---

## How to Create a Scene

### 1. Create the header file

```cpp
// Game/Scenes/MainMenuScene.h
#pragma once
#include "../../Util/Scene/BaseScene.h"

class MainMenuScene : public Scene {
public:
    void OnEnter() override;
    void OnExit() override;
    void Update(float deltaTime) override;
    void Render() override;
};
```

### 2. Create the implementation file

```cpp
// Game/Scenes/MainMenuScene.cpp
#include "MainMenuScene.h"
#include "../../Util/RenderPipeline/DirectX.h"
#include "../../Util/Renderer/QuadRenderer.h"
#include "../../Util/Font/FontRenderer.h"
#include "../../Util/Input/InputHandler.h"

void MainMenuScene::OnEnter() {
    // load menu assets, reset state
}

void MainMenuScene::OnExit() {
    // release menu assets
}

void MainMenuScene::Update(float deltaTime) {
    if (InputHandler::IsKeyJustPressed(VK_RETURN)) {
        // handle selection
    }
}

void MainMenuScene::Render() {
    ID3D12GraphicsCommandList* cmdList = DirectX::GetCommandList();

    // draw background, buttons, text using QuadRenderer and FontRenderer
    QuadRenderer::DrawQuad(cmdList, 0.0f, 0.0f, 600.0f, 600.0f, 0.05f, 0.05f, 0.1f, 1.0f);
    FontRenderer::DrawText(cmdList, "Maze Runner", 180.0f, 80.0f, 48.0f, 1.0f, 1.0f, 1.0f, 1.0f);
}
```

### 3. Set it as the active scene in `MazeMain.cpp`

```cpp
#include "Game/Scenes/MainMenuScene.h"

int main() {
    CreateMainWindow();
    AttachDirectX();
    InitRenderers();
    StartTicking();

    SceneManager::SetScene(new MainMenuScene());

    MainLoop();
    return 0;
}
```

---

## How Scene Transitions Work

To transition from one scene to another, any scene (or any system that has access to `SceneManager`) simply calls `SetScene()` with a new scene instance.

```cpp
// Inside Level1Scene::Update(), when the player reaches the exit:
SceneManager::SetScene(new Level2Scene());
```

`SetScene()` does the following in order:
1. Calls `currentScene->OnExit()` - the old scene cleans itself up
2. Calls `delete currentScene` - the old scene's memory is freed
3. Sets `currentScene` to the new scene pointer
4. Calls `currentScene->OnEnter()` - the new scene loads its assets

The old scene is completely destroyed before the new one starts. There is no overlap.

---

## Common Scene Transition Patterns

### Linear progression (level to level)

```cpp
// Level1Scene.cpp
void Level1Scene::Update(float deltaTime) {
    if (playerReachedExit) {
        SceneManager::SetScene(new Level2Scene());
    }
}
```

### Returning to a menu

```cpp
// GameOverScene.cpp
void GameOverScene::Update(float deltaTime) {
    if (playerPressedRestart) {
        SceneManager::SetScene(new MainMenuScene());
    }
}
```

### Cutscene that leads into a level

```cpp
// CutsceneScene.cpp
void CutsceneScene::Update(float deltaTime) {
    timer += deltaTime;
    if (timer >= cutsceneDuration) {
        SceneManager::SetScene(new Level1Scene());
    }
}
```

### Passing data between scenes

`SetScene()` takes a raw pointer so you can use the constructor of the new scene to pass data in:

```cpp
// Level1Scene transitions to Level2 and passes the player's score
SceneManager::SetScene(new Level2Scene(currentScore));
```

```cpp
// Level2Scene.h
class Level2Scene : public Scene {
public:
    Level2Scene(int startingScore);
    // ...
private:
    int score;
};
```

---

## Recommended Folder Structure

```
CMR.Base/
    Util/
        Scene/
            BaseScene.h         <- the abstract base class, never edit this
    Game/
        SceneManager/
            SceneManager.h
            SceneManager.cpp
        Scenes/
            MainMenuScene.h
            MainMenuScene.cpp
            Level1Scene.h
            Level1Scene.cpp
            GameOverScene.h
            GameOverScene.cpp
```

Keep all concrete scenes under `Game/Scenes/`. The `Util/Scene/` folder is infrastructure and should not contain game-specific code.

---

## Rules

- A scene **must not** close or reset the DirectX command list. It only records into it.
- A scene **must not** call `SceneManager::SetScene()` from inside `Render()`. Only call it from `Update()`.
- Always use `override` when implementing the four virtual methods. This lets the compiler catch typos.
- The `SceneManager` owns the scene pointer and is responsible for deleting it. Never `delete` a scene yourself from outside `SceneManager`.
