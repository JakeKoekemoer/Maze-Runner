#include "MainMenuScene.h"
#include "../../Util/RenderPipeline/DirectX.h"
#include "../../Util/Renderer/QuadRenderer.h"
#include "../../Util/Font/FontRenderer.h"
#include "../../Util/Input/InputHandler.h"
#include "../../Util/Console/Console.h"
#include "../SceneManager/SceneManager.h"
#include "../Settings/SettingsScene.h"
#include <Windows.h>

// ---- Layout constants (logical 600x600 pixel space) ----
static constexpr float SCREEN_W = 600.0f;
static constexpr float SCREEN_H = 600.0f;

static constexpr float BTN_W = 220.0f;
static constexpr float BTN_H = 52.0f;
static constexpr float BTN_GAP = 18.0f;
static constexpr float BTN_START_Y = 280.0f;

// Title
static constexpr float TITLE_SIZE = 72.0f;
static constexpr float TITLE_Y = 120.0f;

// Colours
static constexpr float BG_R = 0.08f, BG_G = 0.08f, BG_B = 0.12f;
static constexpr float PANEL_R = 0.12f, PANEL_G = 0.12f, PANEL_B = 0.18f;

static constexpr float BTN_R = 0.18f, BTN_G = 0.20f, BTN_B = 0.30f;
static constexpr float BTN_HOVER_R = 0.30f, BTN_HOVER_G = 0.34f, BTN_HOVER_B = 0.52f;

static constexpr float TEXT_R = 0.90f, TEXT_G = 0.90f, TEXT_B = 0.95f;
static constexpr float TITLE_R = 1.0f, TITLE_G = 0.85f, TITLE_B = 0.30f;

// ---- Helpers ----

bool MainMenuScene::IsMouseOver(const ButtonRect& rect, int mx, int my) const {
    return mx >= rect.x && mx <= rect.x + rect.width &&
           my >= rect.y && my <= rect.y + rect.height;
}

void MainMenuScene::InitLayout() {
    float centerX = (SCREEN_W - BTN_W) / 2.0f;
    for (int i = 0; i < BUTTON_COUNT; ++i) {
        buttons[i] = {
            centerX,
            BTN_START_Y + i * (BTN_H + BTN_GAP),
            BTN_W,
            BTN_H
        };
    }
}

// ---- Scene interface ----

void MainMenuScene::OnEnter() {
    InitLayout();
    hoveredButton = -1;
    Console::WriteLine("MainMenuScene: entered.");
}

void MainMenuScene::OnExit() {
    Console::WriteLine("MainMenuScene: exited.");
}

void MainMenuScene::Update(float deltaTime) {
    int mx, my;
    InputHandler::GetMousePos(mx, my);

    hoveredButton = -1;
    for (int i = 0; i < BUTTON_COUNT; ++i) {
        if (IsMouseOver(buttons[i], mx, my)) {
            hoveredButton = i;
            break;
        }
    }

    if (InputHandler::IsMouseJustClicked() && hoveredButton >= 0) {
        switch (hoveredButton) {
        case BTN_PLAY:
            Console::WriteLine("MainMenuScene: Play clicked - not yet implemented.");
            break;
        case BTN_SETTINGS:
            SceneManager::SetScene(new SettingsScene());
            break;
        case BTN_QUIT:
            PostQuitMessage(0);
            break;
        }
    }
}

void MainMenuScene::Render() {
    ID3D12GraphicsCommandList* cmd = DirectX::GetCommandList();

    // Background
    QuadRenderer::DrawQuad(cmd, 0, 0, SCREEN_W, SCREEN_H, BG_R, BG_G, BG_B, 1.0f);

    // Centre panel behind buttons
    float panelPad = 30.0f;
    float panelH = BUTTON_COUNT * BTN_H + (BUTTON_COUNT - 1) * BTN_GAP + panelPad * 2.0f;
    QuadRenderer::DrawQuad(cmd,
        buttons[0].x - panelPad,
        BTN_START_Y - panelPad,
        BTN_W + panelPad * 2.0f,
        panelH,
        PANEL_R, PANEL_G, PANEL_B, 1.0f
    );

    // Title
    // Approximate width of "CMR" at TITLE_SIZE to centre it (~0.6 * size per char)
    float titleApproxW = 3.0f * TITLE_SIZE * 0.6f;
    float titleX = (SCREEN_W - titleApproxW) / 2.0f;
    FontRenderer::DrawText(cmd, "CMR", titleX, TITLE_Y, TITLE_SIZE,
        TITLE_R, TITLE_G, TITLE_B, 1.0f);

    // Buttons
    const char* labels[BUTTON_COUNT] = { "Play", "Settings", "Quit" };
    for (int i = 0; i < BUTTON_COUNT; ++i) {
        bool hovered = (hoveredButton == i);
        float br = hovered ? BTN_HOVER_R : BTN_R;
        float bg = hovered ? BTN_HOVER_G : BTN_G;
        float bb = hovered ? BTN_HOVER_B : BTN_B;

        QuadRenderer::DrawQuad(cmd,
            buttons[i].x, buttons[i].y, buttons[i].width, buttons[i].height,
            br, bg, bb, 1.0f
        );

        // Centre label text inside button (~0.55 * size per char)
        float labelSize = 22.0f;
        int labelLen = 0;
        const char* lbl = labels[i];
        while (lbl[labelLen]) ++labelLen;
        float labelW = labelLen * labelSize * 0.55f;
        float labelX = buttons[i].x + (buttons[i].width - labelW) / 2.0f;
        float labelY = buttons[i].y + (buttons[i].height - labelSize) / 2.0f;

        FontRenderer::DrawText(cmd, labels[i], labelX, labelY, labelSize,
            TEXT_R, TEXT_G, TEXT_B, 1.0f);
    }
}
