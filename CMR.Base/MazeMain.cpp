#include "Util/Console/Console.h"
#include <wtypes.h>
#include "Util/Window/Window.h"
#include "Util/ErrorHandle/ErrHandle.h"
#include "Util/RenderPipeline/DirectX.h"
#include "Util/GameClock/GameClock.h"
#include "Util/Input/InputHandler.h"
#include "Util/Renderer/QuadRenderer.h"
#include "Util/Font/FontRenderer.h"
#include "Game/SceneManager/SceneManager.h"
#include "Game/MainMenu/MainMenuScene.h"

#pragma region Setup Methods

void ToggleTimestamps() {
	Console::IncludeConsoleTimestamp();
	Console::WriteLine("Application Start.");
	Console::WriteLine("");
}

void CreateMainWindow() {
	Console::WriteLine("Retrieving HInstance handle.");
	HINSTANCE hInstance = GetModuleHandle(NULL);
	Console::WriteLine("hInstance retrieved. Setting window handle.");

	Window::SetHInstance(hInstance);
	Console::WriteLine("Handle set successfully.");

	Console::WriteLine("Creating main window.");
	int WindowHandle = Window::CreateMainWindow();

	if (WindowHandle == 0)
	{
		std::string LastErr = ErrHandle::GetLastErrorMessage();
		Console::WriteLine(LastErr);
		Console::WriteLine("Main window create FAILED.");
	}
	else
		Console::WriteLine("Main window created succeessfuly.");
	Console::WriteLine("");
}

void AttachDirectX() {
	Console::WriteLine("DirectX Setup - START.");

	DirectX::SetupDebugController();
	Console::WriteLine("DirectX Debug Controller setup successful.");

	DirectX::CreateGPUFactory();
	Console::WriteLine("DirectX GPU Factory setup successful.");

	DirectX::CreateDrawDevice();
	Console::WriteLine("DirectX Draw Device setup successful.");

	DirectX::SetupDirectXQueues();
	Console::WriteLine("DirectX Queues setup successful.");

	DirectX::SetupSwapChain();
	Console::WriteLine("DirectX Swap Chain setup successful.");

	DirectX::SetupRenderTargetViewHeap();
	Console::WriteLine("DirectX Render Target View Heap setup successful.");

	DirectX::SetupRenderTargets();
	Console::WriteLine("DirectX Setup render targets successful.");

	DirectX::SetupCommandAllocatorAndList();
	Console::WriteLine("DirectX Command Allocator & Command List setup successful.");

	DirectX::SetupGPUFence();
	Console::WriteLine("DirectX GPU Fence setup succesful.");
}

void StartTicking() {
	GameClock::Start();
	Console::WriteLine("Game clock start successful.");

	SceneManager::SetScene(new MainMenuScene());
	Console::WriteLine("Initial scene set: MainMenuScene.");
	Console::WriteLine("");
}

void InitRenderers() {
	Console::WriteLine("Renderer Init - START.");

	bool quadOk = QuadRenderer::Init(DirectX::GetDevice());
	Console::WriteLine(quadOk ? "QuadRenderer init successful." : "QuadRenderer init FAILED.");

	DirectX::OpenCommandListForSetup();
	bool fontOk = FontRenderer::Init(
		DirectX::GetDevice(),
		DirectX::GetCommandList(),
		DirectX::GetCommandQueue()
	);
	Console::WriteLine(fontOk ? "FontRenderer init successful." : "FontRenderer init FAILED.");

	Console::WriteLine("Renderer Init - END.");
	Console::WriteLine("");
}

#pragma endregion Setup Methods

void MainLoop() {
	MSG msg = {};
	bool running = true;

	while (running) {
		// Tick over to the next value
		GameClock::Tick();

		// Snapshot input state for this frame
		InputHandler::BeginFrame();

		while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
			if (msg.message == WM_QUIT)
				running = false;
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		
		if (running) {
			SceneManager::Update(GameClock::GetDeltaTime());
			DirectX::RenderFrame();
		}
	}
}

int main() {
	// Setup for the Main Loop
	ToggleTimestamps();
	CreateMainWindow();
	AttachDirectX();
	InitRenderers();
	StartTicking();

	// Actual Game Loop
	MainLoop();

	// Terminate with no error code.
	return 0;
}