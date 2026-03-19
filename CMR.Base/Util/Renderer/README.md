# Quad Renderer

## Overview

`QuadRenderer` draws axis-aligned, solid-colour filled rectangles using Direct3D 12. It is the foundation for all 2D rendering — buttons, backgrounds, health bars, panels, and any other solid shape. Coordinates are supplied in screen pixels; conversion to the GPU's NDC (Normalised Device Coordinates) space is handled internally.

All members are static — you never instantiate this class.

---

## How It Works

D3D12 requires a root signature (describing what data the shaders will receive), a pipeline state object (PSO, describing which shaders to use and how to blend/rasterise), and a draw call. `QuadRenderer` owns all of this for solid-colour quads.

Rather than uploading vertex data to a buffer, the vertices for each quad are generated **procedurally inside the vertex shader** using `SV_VertexID`. The CPU only needs to send 8 floats per quad (position, size, colour) as root constants.

```
DrawQuad() called by a scene
    → converts pixel coords → NDC
    → SetPipelineState(quadPSO)
    → SetGraphicsRootSignature(quadRS)
    → SetGraphicsRoot32BitConstants(8 floats)
    → DrawInstanced(6, 1, 0, 0)       // 6 vertices = 2 triangles = 1 quad
```

---

## Setup

`QuadRenderer::Init()` is called once during startup from `InitRenderers()` in `MazeMain.cpp`. It loads the compiled shader blobs (`Quad_vs.cso` and `Quad_ps.cso`) from the output directory and creates the root signature and PSO.

You do not need to call `Init()` yourself.

---

## Public API

| Method | Description |
|---|---|
| `Init(ID3D12Device* device)` | One-time setup. Creates the root signature and PSO. Returns `true` on success. Called from `MazeMain.cpp`. |
| `Shutdown()` | Releases all D3D12 resources. |
| `DrawQuad(cmdList, x, y, width, height, r, g, b, a)` | Draws one filled rectangle. |

### `DrawQuad` parameters

| Parameter | Type | Description |
|---|---|---|
| `cmdList` | `ID3D12GraphicsCommandList*` | The active command list. Get it from `DirectX::GetCommandList()`. |
| `x` | `float` | Left edge of the rectangle in screen pixels (origin is top-left). |
| `y` | `float` | Top edge of the rectangle in screen pixels. |
| `width` | `float` | Width in pixels. |
| `height` | `float` | Height in pixels. |
| `r, g, b, a` | `float` | Colour components. Each in the range `[0.0, 1.0]`. `a = 1.0` is fully opaque. |

---

## Usage in a Scene

```cpp
#include "../../Util/Renderer/QuadRenderer.h"
#include "../../Util/RenderPipeline/DirectX.h"

void MainMenuScene::Render() {
    ID3D12GraphicsCommandList* cmdList = DirectX::GetCommandList();

    // Dark background panel behind the menu
    QuadRenderer::DrawQuad(cmdList, 0.0f, 0.0f, 600.0f, 600.0f, 0.05f, 0.05f, 0.1f, 1.0f);

    // Button: unselected (dark grey)
    QuadRenderer::DrawQuad(cmdList, 200.0f, 250.0f, 200.0f, 50.0f, 0.2f, 0.2f, 0.2f, 1.0f);

    // Button: selected highlight (accent colour)
    QuadRenderer::DrawQuad(cmdList, 200.0f, 250.0f, 200.0f, 50.0f, 0.3f, 0.6f, 1.0f, 1.0f);
}
```

---

## Coordinate System

The screen origin `(0, 0)` is the **top-left** corner of the window. X increases to the right, Y increases downward. This matches the standard 2D screen convention and matches how `InputHandler::GetMousePos()` reports mouse coordinates.

```
(0,0) ──────────────────── (600,0)
  |                              |
  |      (200,250) ─────────     |
  |      |  button (200x50) |    |
  |      ────────── (400,300)    |
  |                              |
(0,600) ────────────────── (600,600)
```

---

## Shaders

The shaders live in `Assets/Shaders/Quad.hlsl` and are compiled to `Quad_vs.cso` and `Quad_ps.cso` in the build output directory as part of the Visual Studio build. `QuadRenderer::Init()` loads these `.cso` files at startup using `D3DReadFileToBlob`.

If you modify `Quad.hlsl` you must rebuild the project for the changes to take effect.

---

## Notes

- Always call `DrawQuad()` from inside a scene's `Render()` method only. The command list is only open during the render pass.
- Alpha blending is enabled. A quad with `a < 1.0` will blend with whatever was drawn behind it. Draw background elements first (lower `Render()` calls happen first).
- The screen dimensions are currently hardcoded to `600×600` inside `QuadRenderer`. If the window size changes in the future, `screenWidth` and `screenHeight` will need to be updated to match.
