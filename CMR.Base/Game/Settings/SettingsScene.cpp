#include "SettingsScene.h"
#include "../../Util/RenderPipeline/DirectX.h"
#include "../../Util/Renderer/QuadRenderer.h"
#include "../../Util/Font/FontRenderer.h"
#include "../../Util/Input/InputHandler.h"
#include "../../Util/Console/Console.h"
#include "../SceneManager/SceneManager.h"
#include "../MainMenu/MainMenuScene.h"

static constexpr float SCREEN_W = 600.0f;
static constexpr float SCREEN_H = 600.0f;

static constexpr float BACK_BTN_W = 160.0f;
static constexpr float BACK_BTN_H = 48.0f;
static constexpr float BACK_BTN_X = (SCREEN_W - BACK_BTN_W) / 2.0f;
static constexpr float BACK_BTN_Y = 460.0f;

// Colours
static constexpr float BG_R = 0.08f, BG_G = 0.08f, BG_B = 0.12f;
static constexpr float PANEL_R = 0.12f, PANEL_G = 0.12f, PANEL_B = 0.18f;
static constexpr float BTN_R = 0.18f, BTN_G = 0.20f, BTN_B = 0.30f;
static constexpr float BTN_HOVER_R = 0.30f, BTN_HOVER_G = 0.34f, BTN_HOVER_B = 0.52f;
static constexpr float TEXT_R = 0.90f, TEXT_G = 0.90f, TEXT_B = 0.95f;
static constexpr float TITLE_R = 1.0f, TITLE_G = 0.85f, TITLE_B = 0.30f;

bool SettingsScene::IsMouseOver(const BackButtonRect& rect, int mx, int my) const {
    return mx >= rect.x && mx <= rect.x + rect.width &&
           my >= rect.y && my <= rect.y + rect.height;
}

void SettingsScene::OnEnter() {
    backButton = { BACK_BTN_X, BACK_BTN_Y, BACK_BTN_W, BACK_BTN_H };
    backHovered = false;
    Console::WriteLine("SettingsScene: entered.");
}

void SettingsScene::OnExit() {
    Console::WriteLine("SettingsScene: exited.");
}

void SettingsScene::Update(float deltaTime) {
    int mx, my;
    InputHandler::GetMousePos(mx, my);
    backHovered = IsMouseOver(backButton, mx, my);

    if (InputHandler::IsMouseJustClicked() && backHovered) {
        SceneManager::SetScene(new MainMenuScene());
    }
}

void SettingsScene::Render() {
    ID3D12GraphicsCommandList* cmd = DirectX::GetCommandList();

    // Background
    QuadRenderer::DrawQuad(cmd, 0, 0, SCREEN_W, SCREEN_H, BG_R, BG_G, BG_B, 1.0f);

    // Centre panel
    float panelX = 80.0f, panelY = 100.0f;
    float panelW = SCREEN_W - panelX * 2.0f;
    float panelH = 420.0f;
    QuadRenderer::DrawQuad(cmd, panelX, panelY, panelW, panelH, PANEL_R, PANEL_G, PANEL_B, 1.0f);

    // Title
    float titleSize = 52.0f;
    float titleApproxW = 8.0f * titleSize * 0.6f; // "Settings" = 8 chars
    float titleX = (SCREEN_W - titleApproxW) / 2.0f;
    FontRenderer::DrawText(cmd, "Settings", titleX, 130.0f, titleSize,
        TITLE_R, TITLE_G, TITLE_B, 1.0f);

    // Coming soon note
    float noteSize = 20.0f;
    float noteApproxW = 12.0f * noteSize * 0.55f; // "Coming Soon!" = 12 chars
    float noteX = (SCREEN_W - noteApproxW) / 2.0f;
    FontRenderer::DrawText(cmd, "Coming Soon!", noteX, 260.0f, noteSize,
        TEXT_R, TEXT_G, TEXT_B, 0.6f);

    // Back button
    float br = backHovered ? BTN_HOVER_R : BTN_R;
    float bg = backHovered ? BTN_HOVER_G : BTN_G;
    float bb = backHovered ? BTN_HOVER_B : BTN_B;
    QuadRenderer::DrawQuad(cmd,
        backButton.x, backButton.y, backButton.width, backButton.height,
        br, bg, bb, 1.0f
    );

    float labelSize = 22.0f;
    float labelW = 4.0f * labelSize * 0.55f; // "Back" = 4 chars
    float labelX = backButton.x + (backButton.width - labelW) / 2.0f;
    float labelY = backButton.y + (backButton.height - labelSize) / 2.0f;
    FontRenderer::DrawText(cmd, "Back", labelX, labelY, labelSize,
        TEXT_R, TEXT_G, TEXT_B, 1.0f);
}
