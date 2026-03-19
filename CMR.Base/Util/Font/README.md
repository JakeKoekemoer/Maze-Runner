# Font Renderer

## Overview

`FontRenderer` renders text to the screen using Direct3D 12. It reads the `Delius-Regular.ttf` font file, rasterises it into a greyscale texture atlas using `stb_truetype`, and uploads that atlas to the GPU once at startup. At runtime, `DrawText()` issues one textured quad per character.

All members are static — you never instantiate this class.

---

## How It Works

### Startup (once)

```
FontRenderer::Init()
    → Read Assets/Fonts/Delius/Delius-Regular.ttf from disk
    → stbtt_BakeFontBitmap()              rasterise glyphs into a 512×512 greyscale bitmap
    → Upload bitmap → D3D12 R8_UNORM texture (the "atlas")
    → Create SRV descriptor heap          so shaders can sample the atlas
    → Load Text_vs.cso / Text_ps.cso      the compiled text shaders
    → Create root signature + PSO
```

### Per character (each DrawText call)

```
DrawText()
    → iterate each character in the string
    → look up glyph UV region in the atlas (from stbtt_bakedchar data)
    → convert pixel position → NDC
    → push 12 root constants (position, size, colour, UV min, UV max)
    → DrawInstanced(6, 1, 0, 0)           one quad = 2 triangles
    → advance cursor by glyph xadvance
```

The pixel shader samples the atlas's red channel and uses it as the alpha value for the output pixel, so only the glyph pixels are opaque.

---

## Setup

`FontRenderer::Init()` is called once during startup from `InitRenderers()` in `MazeMain.cpp`. The call needs an open command list and the command queue so the atlas texture can be uploaded to the GPU before the first frame renders.

You do not need to call `Init()` yourself.

---

## Public API

| Method | Description |
|---|---|
| `Init(device, cmdList, cmdQueue)` | One-time setup. Bakes the font, uploads the atlas, creates the PSO. Returns `true` on success. Called from `MazeMain.cpp`. |
| `Shutdown()` | Releases all D3D12 resources. |
| `DrawText(cmdList, text, x, y, pixelSize, r, g, b, a)` | Renders a string. |

### `DrawText` parameters

| Parameter | Type | Description |
|---|---|---|
| `cmdList` | `ID3D12GraphicsCommandList*` | The active command list. Get it from `DirectX::GetCommandList()`. |
| `text` | `const char*` | Null-terminated ASCII string to render. |
| `x` | `float` | Left edge of the first character in screen pixels (top-left origin). |
| `y` | `float` | Top of the text line in screen pixels. |
| `pixelSize` | `float` | Desired font height in pixels. The atlas is baked at 32px; other sizes are scaled from it. |
| `r, g, b` | `float` | Text colour. Each in the range `[0.0, 1.0]`. |
| `a` | `float` | Text opacity. `1.0` is fully opaque. |

---

## Usage in a Scene

```cpp
#include "../../Util/Font/FontRenderer.h"
#include "../../Util/RenderPipeline/DirectX.h"

void MainMenuScene::Render() {
    ID3D12GraphicsCommandList* cmdList = DirectX::GetCommandList();

    // Game title — large white text near the top
    FontRenderer::DrawText(cmdList, "Maze Runner", 180.0f, 80.0f, 48.0f, 1.0f, 1.0f, 1.0f, 1.0f);

    // Menu items — smaller, with a yellow highlight on the selected item
    FontRenderer::DrawText(cmdList, "Start Game", 230.0f, 260.0f, 24.0f, 1.0f, 1.0f, 0.3f, 1.0f);
    FontRenderer::DrawText(cmdList, "Options",    230.0f, 310.0f, 24.0f, 0.8f, 0.8f, 0.8f, 1.0f);
    FontRenderer::DrawText(cmdList, "Quit",       230.0f, 360.0f, 24.0f, 0.8f, 0.8f, 0.8f, 1.0f);
}
```

---

## The Font Atlas

The atlas is a single `512×512` greyscale texture. It contains every printable ASCII character from space (32) to tilde (126) — 96 glyphs in total — rasterised at 32px. `stb_truetype` packs them in rows from left to right, top to bottom.

Each character's bounding box and UV coordinates within the atlas are stored in the `bakedCharData` array at startup. `DrawText()` looks up these values for each character to determine where in the atlas to sample and how large to draw the quad.

```
Atlas (512×512)
┌──────────────────────────────────────────┐
│  !"#$%&'()*+,-./0123456789:;<=>?         │
│ @ABCDEFGHIJKLMNOPQRSTUVWXYZ[\]^_         │
│ `abcdefghijklmnopqrstuvwxyz{|}~          │
│ (remaining space unused)                 │
└──────────────────────────────────────────┘
```

---

## The Font: Delius

The typeface used is [Delius](https://fonts.google.com/specimen/Delius), a handwritten-style font licensed under the SIL Open Font License (OFL). The font file lives at `Assets/Fonts/Delius/Delius-Regular.ttf`. The license text is in `Assets/Fonts/Delius/OFL.txt`.

If you want to change the font, replace `Delius-Regular.ttf` and update the path in `FontRenderer::Init()` inside `FontRenderer.cpp`.

---

## Shaders

The shaders live in `Assets/Shaders/Text.hlsl` and are compiled to `Text_vs.cso` and `Text_ps.cso` in the build output directory. `FontRenderer::Init()` loads these `.cso` files at startup using `D3DReadFileToBlob`.

If you modify `Text.hlsl` you must rebuild the project for the changes to take effect.

---

## stb_truetype

The font rasterisation is handled by `stb_truetype`, a public-domain single-header library by Sean Barrett. The header lives at `Util/Font/stb_truetype.h`. The `#define STB_TRUETYPE_IMPLEMENTATION` that activates its implementation is placed **only** in `FontRenderer.cpp` — if you include `stb_truetype.h` anywhere else, do not add that define or you will get linker errors from duplicate definitions.

---

## Notes

- Always call `DrawText()` from inside a scene's `Render()` method only. The command list is only open during the render pass.
- Text supports printable ASCII (space through tilde). Non-ASCII characters, Unicode, and control characters are skipped and replaced with a small gap.
- The `pixelSize` parameter is a scale multiplier relative to the 32px bake size. For example, `pixelSize = 64.0f` renders the font at double size. Very small sizes (below ~12px) may look blurry due to the fixed atlas resolution.
- Text rendering uses alpha blending. Draw any background quads **before** drawing text on top.
- The screen dimensions are currently hardcoded to `600×600` inside `FontRenderer`. If the window size changes in the future, `screenWidth` and `screenHeight` will need to be updated.
