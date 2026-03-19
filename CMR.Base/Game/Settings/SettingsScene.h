#pragma once
#include "../../Util/Scene/BaseScene.h"

struct BackButtonRect {
    float x, y, width, height;
};

class SettingsScene : public Scene {
public:
    void OnEnter() override;
    void OnExit() override;
    void Update(float deltaTime) override;
    void Render() override;

private:
    BackButtonRect backButton{};
    bool backHovered = false;

    bool IsMouseOver(const BackButtonRect& rect, int mx, int my) const;
};
