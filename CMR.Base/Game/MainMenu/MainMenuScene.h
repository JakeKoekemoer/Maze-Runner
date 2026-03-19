#pragma once
#include "../../Util/Scene/BaseScene.h"

struct ButtonRect {
    float x, y, width, height;
};

class MainMenuScene : public Scene {
public:
    void OnEnter() override;
    void OnExit() override;
    void Update(float deltaTime) override;
    void Render() override;

private:
    static constexpr int BUTTON_COUNT = 3;

    // Button indices
    static constexpr int BTN_PLAY     = 0;
    static constexpr int BTN_SETTINGS = 1;
    static constexpr int BTN_QUIT     = 2;

    ButtonRect buttons[BUTTON_COUNT];
    int hoveredButton = -1;

    void InitLayout();
    bool IsMouseOver(const ButtonRect& rect, int mx, int my) const;
};
